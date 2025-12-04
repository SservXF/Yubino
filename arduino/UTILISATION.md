# Utilisation du Makefile

Pour clean le projet, utilisez la commande suivante dans un terminal à la racine du projet :

```bash
make clean
```

Pour assembler et générer le fichier hexadécimal à injecter dans l'ATmega328P, utilisez la commande suivante dans un terminal à la racine du projet :

```bash
make
```

Cela produira un fichier `program.hex` que vous pourrez ensuite injecter dans l'ATmega328P à l'aide de la commande `avrdude` de l'étape suivante.

# Commande pour injecter le programme dans l'ATmega328P sur Windows 11

```bash
avrdude -patmega328p -carduino -PCOM5 -b115200 -Uflash:w:program.hex
```

PS : COM5 est à adapter selon le port série utilisé de la machine.