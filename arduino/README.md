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
- `utils.*` : constantes de protocole, structures communes, fonctions d'aide (envoi d'erreurs, allocation, etc...).
- `uECC/` : bibliothèque micro-ecc utilisée pour les opérations cryptographiques.

## Construction
1. Compiler avec `make` pour produire le binaire `.hex`.
2. Flasher sur la carte avec `avrdude` (commande disponible dans le fichier `UTILISATION.md`).

## Schéma électrique

Le schéma électrique se trouve dans le dossier `schema/`

## Remarques
- Nous sommes sur **Windows 11**, utilisant **WSL2** pour la compilation du projet, et le **shell Windows** pour le flashage via `avrdude` (à confirmer si cela change quelque chose par rapport à un environnement Linux natif).
- Le **Makefile** n'est pas parfait à 100%, si lors de la compilation vous avez des warnings, n'hésitez pas à faire un `make clean` avant de relancer la compilation.
- Pour la gestion de la mémoire non-volatile, nous avons utilisé la mémoire EEPROM intégrée de l'ATmega328P pour stocker les credentials de manière simple.
- Lorsqu'on est connecté à un compte, et qu'ensuite on fait un reset des credentials, on reste connecté à ce compte (même si le credential a été supprimé). Mais nous supposons que c'est un problème du côté du client (shell Yubino), et non pas de l'authenticator.
- Nous avons fixé le nombre de credentials stockables à 8. Cela peut être modifié en changeant la constante `MAX_CREDENTIAL_RECORDS` dans `utils.h`.
- Au niveau des structures stockant les trames, nous avons essayé de minimiser l'allocation de mémoire pour chaque type de trame. Toutes ces structures sont définies dans `utils.h`.
- Nous n'avons pas touché à l'endianness des données, puisqu'il est automatiquement décidé lors de la compilation par le compilateur `avr-gcc` en fonction de l'architecture cible, dans notre cas `-mmcu=atmega328p` qui est une architecture little-endian.

## Choix techniques

### **Générateur de nombres aléatoires (RNG)**

Pour implémenter le générateur de nombres aléatoires nécessaire à la génération de clés ECDSA, nous avons dû trouver une source d'entropie matérielle sur l'**ATmega328P**. En effet, la bibliothèque uECC exige un RNG cryptographiquement robuste pour générer les clés privées de manière sécurisée.

Nous avons opté pour une approche combinant deux sources de bruit :

- **L'ADC :** En laissant une entrée ADC flottante (c'est-à-dire que rien n'est connecté physiquement à cette entrée, ce qui est notre cas), le convertisseur capte du bruit électrique ambiant. Nous récupérons les bits de poids faible qui contiennent le plus de variations aléatoires.
- **Le Timer0 :** En parallèle, nous utilisons le registre TCNT0 du Timer0 qui s'incrémente continuellement. Le jitter temporel entre les conversions ADC crée une source d'imprévisibilité supplémentaire.

Pour chaque bit aléatoire, nous combinons ces deux sources avec un XOR (adc_noise_sample() ^ TCNT0), puis nous accumulons 8 bits pour former un octet. Cette méthode permet d'obtenir une entropie suffisante sans composant externe dédié.

Comment l'ADC permet de générer du bruit aléatoire ? Lorsqu'une broche est flottante, elle devient une antenne microscopique qui capte :
- Le bruit électromagnétique ambiant (WiFi, champs électriques des composants voisins, parasites secteur 50Hz, etc...)
- Les variations thermiques au niveau du silicium
- Les fuites de courant internes du microcontrôleur

**Résultat :** la tension lue par l'ADC varie de manière imprévisible d'une mesure à l'autre, même si ces variations sont très faibles. Ces variations constituent du bruit électrique, que nous utilisons comme source d'entropie.

**Remarque :** En affichant nos credentials avec le shell Yubino via la commande `device_list_credentials`, nous avons constaté que ce générateur n'était pas parfaitement uniforme (certains octets apparaissaient plus fréquemment), mais c'est acceptable pour notre usage dans ce projet.

### **UART avec tampon circulaire**

Pour gérer la réception asynchrone des trames via l'UART, nous avons réutilisé une structure de **tampon circulaire** (ring buffer) similaire à celle développée dans un TP précédent. Puisqu'on reçoit des trames de taille variable, le tampon circulaire permet de stocker les données entrantes jusqu'à ce qu'une trame complète soit disponible pour traitement.

**Dimensionnement :**  
Nous avons fixé la taille du buffer à 64 octets (`RX_BUF_SIZE`), suffisante pour contenir la trame la plus longue de notre protocole (une `GET_ASSERTION` fait 41 octets). Ce choix évite les débordements tout en restant économe en RAM.

**Gestion des overflows :**  
Si le buffer est plein et qu'un nouvel octet arrive, l'ancien octet en queue est écrasé (comportement "overwrite"). Dans notre cas d'usage (trames séquentielles avec traitement rapide), cette situation ne se produit jamais en pratique.

### **Structure des trames**

Au départ, nous avions envisagé une approche simple avec une seule structure contenant une union de toutes les trames possibles. Cette solution fonctionne bien sur des systèmes avec beaucoup de RAM, mais **gaspille de la mémoire** sur ATmega328P : chaque allocation réserve la taille maximale (celle de la plus grande trame), même pour une simple commande `RESET` qui ne contient aucune donnée.

Nous avons donc opté pour une **allocation dynamique par type de trame**. À la réception d'une commande, `read_trame()` lit d'abord l'octet identifiant le type, puis alloue via `malloc()` uniquement la structure correspondante (par exemple `RequestTrameMakeCredential` pour une création, `RequestTrameListCredentials` pour un listing). Cette approche réduit la consommation RAM de façon significative, au prix d'une légère complexité dans la gestion de la mémoire (obligation d'appeler `free_trame()` après traitement).

**Limitation :**  
L'utilisation du heap sur AVR peut entraîner de la fragmentation en cas d'allocations/libérations répétées. Dans notre cas, les trames sont traitées séquentiellement et libérées immédiatement, ce qui minimise ce risque.

### **Stockage persistant des credentials (EEPROM)**

Pour conserver les credentials entre les redémarrages de l'authenticator, nous avons utilisé la mémoire EEPROM intégrée de l'ATmega328P. Cette mémoire non-volatile permet de stocker les tuples (SHA1(APP_ID), credentialID, clé privée) de manière permanente sans nécessiter de composant externe.

**Structure de stockage :**
- Nous avons défini un tableau de CredentialRecord directement mappé en EEPROM via l'attribut EEMEM.
- Un compteur g_record_count (également en EEPROM) garde trace du nombre de credentials actuellement stockés.
- La taille maximale est fixée à `MAX_CREDENTIAL_RECORDS = 8` entrées, modifiable dans `utils.h` pour ce projet.

**Gestion des doublons :**
Conformément aux spécifications, si une nouvelle credential est créée pour un APP_ID déjà enregistré, nous remplaçons l'ancienne entrée au lieu d'en créer une nouvelle. La fonction `credential_store_save()` parcourt d'abord le tableau EEPROM pour détecter un SHA1 existant, et écrase l'entrée si trouvée. Sinon, elle ajoute la nouvelle credential à la fin.

**Optimisation des écritures :**
Nous utilisons `eeprom_update_block()` plutôt que `eeprom_write_block()`. Cette fonction ne réécrit que les octets qui ont changé, ce qui prolonge la durée de vie de l'EEPROM.

**Recherche :**
Pour les opérations `GET_ASSERTION` et `LIST_CREDENTIALS`, nous avons implémenté une recherche séquentielle dans l'EEPROM via `credential_store_find_by_appid()` et `credential_store_copy_all()`.

**Réinitialisation :**
La fonction `credential_store_reset()` permet d'effacer proprement toutes les entrées en remettant le compteur à zéro et en écrivant des structures vides.

### **Gestion du consentement utilisateur**

Pour les opérations sensibles (**MAKE_CREDENTIAL**, **GET_ASSERTION**, **RESET**), le sujet exige que l'utilisateur donne explicitement son accord avant que l'authenticator ne procède. Nous avons implémenté cette fonctionnalité dans `userConsent.c` via la fonction `user_consent_request()`.

**Architecture matérielle :**
- **LED externe :** connectée sur la broche D6 (PD6/OC0A) via une résistance de 150Ω. Nous utilisons cette broche car elle supporte le PWM matériel du Timer0, ce qui permet de créer un effet de pulsation fluide sans surcharge CPU.
- **Bouton poussoir :** connecté entre la broche D2 (PD2) et le GND, avec activation du pull-up interne. Cela évite d'avoir besoin d'une résistance externe et simplifie le câblage.

**Effet de pulsation :**
Au lieu d'un simple clignotement on/off toutes les 500ms (de ce que nous avons compris, c'est ce qui est demandé dans le sujet), nous avons préféré implémenter un effet de fondu progressif. La rampe de luminosité contient 30 valeurs PWM qui forment un cycle complet d'environ 1 seconde. Cet effet est géré entièrement par l'interruption de débordement du Timer0 (`ISR(TIMER0_OVF_vect)`), qui met à jour la valeur du registre `OCR0A` toutes les 33ms.

**Optimisation énergétique :**
Au lieu d'une boucle d'attente active qui consommerait inutilement du CPU, nous utilisons le mode IDLE de l'AVR dans la fonction `user_consent_request()`. Le microcontrôleur se met en veille entre chaque interruption du Timer0 et se réveille automatiquement à chaque overflow (environ 1ms). Pendant ce sommeil léger, seuls les timers et l'UART restent actifs, ce qui réduit significativement la consommation électrique.

**Gestion du timeout :**
L'interruption Timer0 incrémente un compteur `consent_ticks` à chaque overflow. Si l'utilisateur ne répond pas dans les 10 secondes (`TIMEOUT_TICKS = 10000`), la fonction retourne false et l'opération est annulée avec un code d'erreur STATUS_ERR_APPROVAL. Cela respecte les bonnes pratiques de sécurité : pas de validation implicite après un délai.

**Anti-rebond :**
Une fois le bouton pressé et le consentement accordé, nous attendons activement que l'utilisateur **relâche le bouton** avant de retourner true. Cela évite qu'un appui prolongé soit interprété comme plusieurs validations rapides si `user_consent_request()` est appelée plusieurs fois de suite.

**Mode test automatique :**
La constante `AUTO_CONFIRMATION` (définie dans `utils.h`) permet de bypasser complètement le consentement utilisateur pour les tests automatisés. Quand elle vaut 1, `user_consent_request()` retourne immédiatement true sans démarrer le Timer0 ni attendre d'interaction physique.

## Résulats des tests

Nous avons lancé tous les tests unitaires fournis avec le shell Yubino, et tous sont passés avec succès.