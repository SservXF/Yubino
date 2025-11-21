# Utilisation du Makefile

Pour assembler et générer le fichier hexadécimal à injecter dans l'ATmega328P, utilisez la commande suivante dans un terminal à la racine du projet :

```bash
make program.hex SRC=nom_du_fichier_avec_extension
```

Par exemple, pour assembler le fichier `main_p4.c`, utilisez :

```bash
make program.hex SRC=main_p4.c
```

Cela produira un fichier `program.hex` que vous pourrez ensuite injecter dans l'ATmega328P à l'aide de la commande `avrdude` de l'étape suivante.

# Commande pour injecter le programme dans l'ATmega328P sur Windows 11

```bash
avrdude -patmega328p -carduino -PCOM5 -b115200 -Uflash:w:program.hex
```

PS : COM5 est à adapter selon le port série utilisé de la machine.

On peut également faire ces deux étapes en une seule commande :

```bash
make upload SRC=nom_du_fichier_avec_extension
```