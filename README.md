# {Juego de carrera}

## Description
Juego de carreras 2D con vista cenital hecho en C++ con raylib (gráficos, audio y entrada) y Box2D (físicas), en que el objetivo es completar 2 vueltas al circuito en el menor tiempo posible. El coche se controla con físicas de Box2D (fuerzas, tracción, derrape y freno de mano), tiene una mecánica de nitro con la barra espaciadora y incluye un sistema de tiempos (actual y mejor tiempo de la sesión).

## Controls
Acelerar	↑ o W
Frenar / marcha atrás	↓ o S
Girar izquierda	← o A
Girar derecha	→ o D
Nitro (boost)	Espacio
Freno de mano	Shift izquierdo
Seleccionar en menús	Enter o Espacio
Reiniciar tras terminar	Enter

## Developers
Jonathan Bermello
Sandra Salvador
Alejandro Pérez
Ruixuan Ji

## Physics Settings
La física está configurada para vista cenital (gravedad 0 en X e Y, gravedad ficticia en Z para la fricción normal).
El coche aplica fuerzas de aceleración, fricción lateral (agarre/derrape), freno de mano y giro mediante torque.
## License

This project is licensed under an unmodified MIT license, which is an OSI-certified license that allows static linking with closed source software. Check [LICENSE](LICENSE) for further details.

{AdditionalLicenses}
