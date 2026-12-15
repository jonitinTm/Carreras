import argparse
import io
import shutil
import subprocess
import tempfile
import zipfile
from pathlib import Path

import numpy as np
from PIL import Image

# One pixel of circuito.png = one block. The map dimensions never change.
BLOCK_SIZE = 16
CHUNK_SIZE = 128

# Original map RGB, Minecraft texture names, target colour, height in blocks.
# Several names are accepted because texture packs use different file names.
BLOCKS = {
    (62, 119, 41): ('grass_block_top grass_top grass', (72, 125, 45), 0),
    (88, 158, 56): ('grass_block_top grass_top grass', (94, 151, 59), 0),
    (86, 152, 56): ('grass_block_top grass_top grass', (90, 145, 54), 0),
    (78, 140, 52): ('grass_block_top grass_top grass', (80, 135, 49), 0),
    (73, 129, 48): ('grass_block_top grass_top grass', (76, 126, 46), 0),
    (56, 113, 35): ('grass_block_top grass_top grass', (61, 110, 39), 0),
    (153, 182, 95): ('grass_block_top grass_top moss_block', (135, 166, 80), 0),
    (125, 162, 79): ('grass_block_top grass_top moss_block', (119, 151, 69), 0),
    (110, 148, 69): ('grass_block_top grass_top moss_block', (106, 140, 62), 0),
    (144, 161, 94): ('coarse_dirt dirt_path_top grass_path_top dirt', (144, 154, 89), 0),
    (178, 172, 119): ('dirt_path_top grass_path_top coarse_dirt dirt', (177, 166, 117), 0),
    (195, 166, 127): ('gravel sand coarse_dirt', (179, 157, 121), 0),
    (69, 96, 113): ('gray_concrete gray_terracotta stone', (70, 87, 99), 0),
    (67, 84, 98): ('gray_concrete gray_terracotta stone', (62, 76, 86), 0),
    (190, 181, 168): ('smooth_stone stone andesite', (180, 177, 165), 0),
    (112, 121, 126): ('stone andesite smooth_stone', (107, 118, 124), 0),
    (148, 152, 155): ('stone andesite smooth_stone', (145, 151, 151), 0),
    (240, 200, 40): ('yellow_concrete yellow_wool sandstone_top', (224, 185, 35), 1),
    (170, 50, 40): ('red_concrete red_wool stone_bricks', (174, 49, 40), 1),
    (40, 170, 220): ('light_blue_concrete light_blue_wool stone_bricks', (44, 153, 192), 1),
    (70, 190, 60): ('lime_concrete lime_wool stone_bricks', (73, 178, 54), 1),
    (200, 44, 44): ('red_concrete red_wool stone_bricks', (193, 48, 41), 0),
    (220, 204, 194): ('white_concrete quartz_block_top white_wool snow', (215, 205, 190), 0),
    (240, 240, 240): ('white_concrete quartz_block_top white_wool snow', (232, 232, 222), 0),
    (245, 245, 245): ('white_concrete quartz_block_top white_wool snow', (242, 242, 234), 0),
    (25, 25, 30): ('black_concrete black_wool deepslate', (30, 30, 33), 0),
    (17, 75, 32): ('oak_leaves leaves_oak spruce_leaves', (34, 86, 36), 4),
}


def ReadTextures(path):
    if path is None:
        return {}
    path = Path(path)
    files = {}
    if path.is_dir():
        for p in sorted(path.rglob('*.png')):
            files.setdefault(p.stem.lower().removeprefix('t_'), p.read_bytes())
    elif path.suffix.lower() == '.zip':
        with zipfile.ZipFile(path) as archive:
            for name in sorted(archive.namelist()):
                if name.lower().endswith('.png'):
                    files.setdefault(Path(name).stem.lower().removeprefix('t_'), archive.read(name))
    elif path.suffix.lower() == '.rar':
        # Windows 10/11 normally ships bsdtar. Read entries without extracting paths.
        tar = shutil.which('tar')
        if tar is None:
            raise RuntimeError('Extract the RAR with 7-Zip and give --textures the extracted folder.')
        listing = subprocess.check_output([tar, '-tf', str(path)], text=True, errors='replace')
        for name in sorted(listing.splitlines()):
            if name.lower().endswith('.png'):
                files.setdefault(Path(name).stem.lower().removeprefix('t_'), subprocess.check_output([tar, '-xOf', str(path), name]))
    else:
        raise ValueError('Textures must be a folder, ZIP or RAR.')
    if not files:
        raise ValueError('No PNG textures found. Extract the archive first if needed.')
    print(f'Found {len(files)} texture names.')
    return files


def Tile(names, colour, textures, rng):
    for name in names.split():
        if name not in textures:
            continue
        im = Image.open(io.BytesIO(textures[name])).convert('RGBA')
        # Animated textures sometimes contain a vertical strip of square frames.
        if im.height > im.width and im.height % im.width == 0:
            im = im.crop((0, 0, im.width, im.width))
        im = im.resize((BLOCK_SIZE, BLOCK_SIZE), Image.Resampling.NEAREST)
        base = Image.new('RGBA', im.size, colour + (255,))
        base.alpha_composite(im)
        pixels = np.array(base.convert('RGB'), dtype=np.float32)
        # Tint the block to preserve the original track palette and its markings.
        average = pixels.mean(axis=(0, 1))
        pixels *= np.array(colour, dtype=np.float32) / np.maximum(average, 12)
        return np.uint8(np.clip(pixels, 0, 255)), name

    # Original fallback pixel art (not copied from Minecraft).
    noise = rng.integers(-15, 16, (BLOCK_SIZE, BLOCK_SIZE, 1))
    if 'grass' in names or 'leaves' in names or 'moss' in names:
        noise = rng.integers(-27, 28, (BLOCK_SIZE, BLOCK_SIZE, 1))
    if 'concrete' in names:
        noise = rng.integers(-8, 9, (BLOCK_SIZE, BLOCK_SIZE, 1))
    pixels = np.array(colour, dtype=np.int16) + noise
    return np.uint8(np.clip(pixels, 0, 255)), 'original fallback'


def BakeLight(height):
    # Cast rays toward the sun from each block. Raised leaves and barrier blocks
    # occlude blocks behind them. This is a simple heightfield shadow bake.
    h, w = height.shape
    padded = np.pad(height, 40)
    shadow = np.zeros_like(height, dtype=np.float32)
    for step in range(1, 25):
        dx = round(step * 0.8)
        dy = round(step * 0.6)
        toward_sun = padded[40-dy:40-dy+h, 40-dx:40-dx+w]
        blocked = toward_sun > height + step * 0.31
        shadow = np.maximum(shadow, blocked * (1.0 - step / 36.0))
    # Slightly darker around taller blocks, warm sunlight on exposed tops.
    rng = np.random.default_rng(42)
    variation = rng.choice([-0.02, 0.0, 0.02], height.shape)
    light = 1.03 - shadow * 0.40 + variation
    return (np.round(np.clip(light, 0.55, 1.08) * 24) / 24).astype(np.float32)


def MakeTrack(source, output, texture_path=None, preview=None):
    source = Path(source)
    output = Path(output)
    pixels = np.array(Image.open(source).convert('RGB'))
    h, w = pixels.shape[:2]
    if (w, h) != (488, 514):
        raise ValueError(f'Expected the Carreras map (488 x 514), got {w} x {h}.')
    textures = ReadTextures(texture_path)
    rng = np.random.default_rng(13)
    tile_ids = np.zeros((h, w), dtype=np.int16)
    height = np.zeros((h, w), dtype=np.float32)
    matched = np.zeros((h, w), dtype=bool)
    tiles = []
    used = set()
    missing = set()
    for i, (rgb, (names, colour, block_height)) in enumerate(BLOCKS.items()):
        mask = np.all(pixels == rgb, axis=2)
        if not mask.any():
            continue
        tile, name = Tile(names, colour, textures, rng)
        if name == 'original fallback':
            missing.add(names.split()[0])
        else:
            used.add(name)
        # Four orientations hide obvious repetition, without changing block boundaries.
        tiles.extend(np.rot90(tile, n).copy() for n in range(4))
        tile_ids[mask] = (len(tiles) - 4) + rng.integers(0, 4, mask.sum())
        height[mask] = block_height
        matched[mask] = True
    if not matched.all():
        unknown = np.unique(pixels[~matched], axis=0)
        raise ValueError(f'Unknown source map colours: {unknown.tolist()}')
    if textures and not used:
        raise ValueError('None of the texture names matched. Use the standard Minecraft block PNG names or edit BLOCKS.')
    if missing:
        print('Original fallback used for:', ', '.join(sorted(missing)))
    if used:
        print('Imported textures:', ', '.join(sorted(used)))
    light = BakeLight(height)
    tile_array = np.array(tiles)
    # Build into a temporary directory, then replace the completed chunks.
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output.parent) as temp:
        temp = Path(temp)
        overview = Image.new('RGB', (w * 2, h * 2)) if preview else None
        for y in range(0, h, CHUNK_SIZE):
            for x in range(0, w, CHUNK_SIZE):
                rows = min(CHUNK_SIZE, h-y)
                cols = min(CHUNK_SIZE, w-x)
                region = np.s_[y:y+rows, x:x+cols]
                chunk = tile_array[tile_ids[region]].astype(np.float32)
                chunk *= light[region][:, :, None, None, None]
                chunk = np.uint8(np.clip(chunk, 0, 255))
                chunk = chunk.transpose(0, 2, 1, 3, 4).reshape(rows*BLOCK_SIZE, cols*BLOCK_SIZE, 3)
                im = Image.fromarray(chunk)
                im.save(temp / f'track_{x//CHUNK_SIZE}_{y//CHUNK_SIZE}.png', compress_level=6)
                if overview:
                    overview.paste(im.resize((cols*2, rows*2), Image.Resampling.BOX), (x*2, y*2))
        if preview:
            overview.save(preview)
        output.mkdir(parents=True, exist_ok=True)
        for p in temp.glob('track_*.png'):
            p.replace(output / p.name)
    print(f'Generated {w*BLOCK_SIZE} x {h*BLOCK_SIZE} pixels in 20 chunks.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Build a 16x16 block version of the Carreras circuit.')
    parser.add_argument('--map', default='Assets/circuito.png')
    parser.add_argument('--output', default='Assets/BlockTrack')
    parser.add_argument('--textures', help='Minecraft block texture folder, ZIP or RAR')
    parser.add_argument('--preview', help='Optional small overview PNG')
    args = parser.parse_args()
    MakeTrack(args.map, args.output, args.textures, args.preview)
