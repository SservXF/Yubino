# Projet Yubino - Arduino

Ce répertoire contient des fichiers source et un Makefile pour générer un programme destiné à être exécuté sur un microcontrôleur ATmega328P.

## Fonctionnement général
- `main.c` initialise l'UART, la gestion du consentement et le générateur aléatoire uECC puis active les interruptions.
- La boucle principale lit des trames (`read_trame`), vérifie le type de commande et appelle les générateurs appropriés (`generate_credential`, `generate_assertion`, `generate_list_credentials`).
- Les opérations sensibles (création, assertion, reset) requièrent un accord utilisateur via `user_consent_request` avant d'émettre la réponse ou l'erreur correspondante.
- Le stockage persistant des credentials est encapsulé dans `credentialStore.c`, avec la possibilité de réinitialiser l'espace mémoire.

## Confirmation automatique

Pour les tests automatisés, définir `AUTO_CONFIRMATION` dans `userConsent.h` permet de bypasser la demande de consentement utilisateur.
- AUTO_CONFIRMATION = 0 : demande de consentement manuel.
- AUTO_CONFIRMATION = 1 : consentement automatique pour toutes les opérations.

## Modules clés
- `uart_buffer.*` : tampon circulaire pour la communication UART.
- `credentialGenerator.*`, `assertionGenerator.*`, `listCredentialsGenerator.*` : construction des différentes trames de réponse.
- `userConsent.*` : lecture de l'entrée matérielle confirmant l'action de l'utilisateur.
- `utils.*` : constantes de protocole, structures communes, fonctions d'aide (envoi d'erreurs, allocation, etc).
- `uECC/` : bibliothèque micro-ecc utilisée pour les opérations cryptographiques.

## Construction
1. Compiler avec `make` pour produire le binaire `.hex`.
2. Flasher sur la carte avec `avrdude` (commande disponible dans le fichier `UTILISATION.md`).

## Schéma électrique

Le schéma électrique se trouve dans le dossier `schema/`

## Remarques
- Au niveau du clignotement de la LED, on a préféré faire un clignotement en dégradé avec une rampe avec une fréquence d'une seconde plutôt qu'un simple on/off avec un changement d'état brusque de 0.5s.
- Pour la gestion de la mémoire non-volatile, nous avons utilisé la mémoire EEPROM intégrée de l'ATmega328P pour stocker les credentials de manière simple.
- Lorsqu'on est connecté à un compte, et qu'ensuite on fait un reset des credentials, on reste connecté à ce compte (même si le credential a été supprimé). Mais nous supposons que c'est un problème du côté du shell Yubino, et non pas de l'authenticator.
- Lors du consentement utilisateur pendant le clignotement de la LED, nous avons mis en place un code permettant de : tant que l'utilisateur maintient le bouton appuyé, le consentement est considéré comme valide, mais il est nécessaire de relâcher le bouton avant que le code puisse continuer son exécution.
- Nous avons fixé le nombre de credentials stockables à 8. Cela peut être modifié en changeant la constante `MAX_CREDENTIAL_RECORDS` dans `utils.h`.
- Au niveau des structures stockant les trames, nous avons essayé de minimiser l'allocation de mémoire pour chaque type de trame. Toutes ces structures sont définies dans `utils.h`.