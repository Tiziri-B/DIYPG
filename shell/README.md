# Le shell DIYPG (phases 3 et 4)

Dans les phases 3 et 4, j'ai fait la partie shell de DIYPG. Le but est que l'utilisateur puisse se servir du programme avec des commandes, depuis le prompt `diypg>`. On peut gérer les clefs, chiffrer et déchiffrer des fichiers, convertir des fichiers entre le binaire et le base64, et signer un fichier puis vérifier sa signature.

**Auteure :** Celia

**Mes fichiers :**
- `shell/interpreter.c/.h`
- `shell/cmd_crypto.c/.h`
- `shell/cmd_sign.c/.h`
- `shell/affichage.c/.h`
- `hash/digest.c/.h`
- `hash/sign.c/.h`

Le SHA-256 (`hash/Sha256/`) est fourni par le prof, je ne l'ai pas modifié.

## 1. Lancer le shell

Le shell est lancé par le `main`, qui appelle `interpreter_run(&kr)` avec l'annuaire de clefs `kr`.

Au démarrage, un message de bienvenue s'affiche. Il change selon l'heure (Bonjour, Bon après-midi, Bonsoir) et il met le nom de l'utilisateur. Il n'apparaît que dans un vrai terminal.

Pour sortir : `quit`, ou `Ctrl+D`.

## 2. Les commandes

| Commande | Ce qu'elle fait |
|---|---|
| `newkeys <keyid> <crypt\|sign>` | génère une paire de clefs |
| `listkeys [<keyid>]` | liste les clefs (ou une seule) |
| `rmkeys <keyid>` | supprime une clef |
| `show <keyid> [pub] [priv]` | affiche une clef |
| `crypt <clair> <chiffre> <keyid>` | chiffre un fichier avec la clef publique (la clef doit être de type `crypt`) |
| `uncrypt <chiffre> <clair> <keyid>` | déchiffre un fichier avec la clef privée (la clef doit être de type `crypt`) |
| `bin-2b64 <fichier_bin> <fichier_b64>` | convertit un fichier en base64 |
| `b64-2bin <fichier_b64> <fichier_bin>` | convertit du base64 en fichier |
| `signtext <fichier> <keyid> <signature>` | signe un fichier avec la clef privée (type `sign`), la signature est écrite en base64 dans `<signature>` |
| `verifysign <fichier> <signature> <keyid>` | vérifie la signature d'un fichier avec la clef publique (type `sign`) |
| `help` | affiche la liste des commandes |
| `quit` | quitte le shell |

Les quatre premières commandes sont celles de Tiziri (`cmd_keys.c`). Moi, j'ai fait les quatre suivantes (`cmd_crypto.c`), puis `signtext` et `verifysign` pour la phase 4 (`cmd_sign.c`). `help` et `quit` sont gérées dans `interpreter.c`.

### Exemple

```text
diypg> crypt message.txt message.enc bob
'message.txt' chiffre dans 'message.enc' avec la clef 'bob'

diypg> uncrypt message.enc message_retrouve.txt bob
'message.enc' dechiffre dans 'message_retrouve.txt' avec la clef 'bob'

diypg> bin-2b64 message.enc message.b64
'message.enc' converti en base64 dans 'message.b64'

diypg> foo
foo : commande inconnue
tape 'help' pour voir les commandes
```

### Messages d'erreur

| Message | Cause |
|---|---|
| `xxx : commande inconnue` | la commande n'existe pas (le shell conseille `help`) |
| `usage : ...` | mauvais nombre de mots |
| `ligne trop longue (254 caracteres maximum)` | la ligne dépasse la taille maximale |
| `crypt : ... id pas trouve` | l'identifiant de clef n'existe pas |
| `crypt : la clef 'x' est de type sign (il faut une clef de type crypt)` | la clef n'est pas de type `crypt` (idem pour `uncrypt`) |
| `crypt : modulo N trop petit` | la clef est trop petite pour chiffrer les blocs |
| `uncrypt : valeur hors limites (...)` | mauvaise clef, ou fichier pas chiffré |
| `... lecture ou ecriture du fichier impossible` | fichier introuvable ou impossible à lire ou écrire |
| `signtext : la clef 'x' est de type crypt (il faut une clef de type sign)` | la clef n'est pas de type `sign` (idem pour `verifysign`) |
| `verifysign : clef 'x' introuvable` | l'identifiant (ou `contact/clef`) n'existe pas |
| `signature INVALIDE : ...` | le fichier a été modifié, ou ce n'est pas la bonne clef, ou la signature est abîmée |

## 3. Comment ça marche

### L'interpréteur (`interpreter.c`)

`interpreter_run` est une boucle. À chaque tour :

1. on affiche le prompt `diypg>` et `fgets` lit la ligne tapée ;
2. si la ligne est trop longue, on affiche une erreur et on jette le reste de la ligne, pour qu'il ne soit pas pris pour une autre commande ;
3. `decouper_ligne` coupe la ligne en mots avec `strtok` (séparateurs : espace, tabulation). Exemple : `crypt a.txt a.enc bob` donne `argv = {"crypt", "a.txt", "a.enc", "bob"}` et `argc = 4` ;
4. ligne vide : on redemande. Premier mot `quit` : on sort ;
5. sinon on cherche le premier mot dans la **table de routage** et on appelle la fonction trouvée avec `(annuaire, argc, argv)`. S'il n'y est pas : « commande inconnue ».

La table de routage est un tableau. Chaque case contient le nom de la commande, sa fonction, sa syntaxe et une description. Comme toutes les fonctions ont la même forme, on peut les mettre dans le même tableau. Pour ajouter une commande, on écrit sa fonction et on ajoute une ligne. La commande `help` parcourt cette table pour afficher la liste, donc elle se met à jour toute seule.

`MAX_ARGS` vaut 5 alors que la commande la plus longue a 4 mots (par exemple `show <keyid> pub priv` ou `signtext <fichier> <keyid> <signature>`). La place en plus sert à voir qu'il y a un mot en trop : avec 5 mots, la commande affiche son `usage`.

### Les commandes `crypt` et `uncrypt` (`cmd_crypto.c`)

Les deux commandes font les mêmes étapes :

1. on vérifie qu'il y a 4 mots, sinon on affiche l'`usage` ;
2. on cherche la clef dans l'annuaire. Pour `crypt`, on accepte aussi `idcontact/idclef` ;
3. on vérifie que la clef est de type `crypt` (le sujet le demande), sinon on affiche un message d'erreur ;
4. `crypt` chiffre avec la clef publique, `uncrypt` déchiffre avec la clef privée ;
5. si la partie RSA renvoie une erreur, on affiche un message lisible.

### Le chiffrement d'un fichier (`rsa_file.c`)

On prend le contenu du fichier et on le découpe en blocs de 4 octets. À la fin, on ajoute toujours 1 à 4 octets de bourrage (padding), tous égaux au nombre d'octets ajoutés. Il y a donc toujours (taille / 4) + 1 blocs, même si la taille est un multiple de 4. On réserve la mémoire pour la taille du fichier chiffré, (taille / 4 + 1) × 8 octets. Puis on chiffre chaque bloc `m` avec `chiffrer_bloc` : `c = m^E mod N`. Chaque `c` est écrit sur 8 octets.

| Fichier | Octets ajoutés | Blocs | Taille chiffrée |
|---|---|---|---|
| « Hello » (5 octets) | `03 03 03` | 2 | 16 octets |
| 8 octets | `04 04 04 04` | 3 | 24 octets |
| vide (0 octet) | `04 04 04 04` | 1 | 8 octets |

Exemple avec « Hello » : `48 65 6C 6C 6F`. Le bourrage donne les blocs `48 65 6C 6C` et `6F 03 03 03`.

**Déchiffrement.** On lit le fichier chiffré par blocs de 8 octets et on déchiffre chaque bloc avec `dechiffrer_bloc` : `m = c^D mod N`, ce qui redonne 4 octets. Après, on regarde le dernier octet `k` (de 1 à 4) et on vérifie que les `k` derniers octets valent tous `k` : `03 03 03` pour 3, `02 02` pour 2, `01` pour 1, `04 04 04 04` pour 4 (un bloc entier). Si c'est bon, on enlève ces `k` octets. Sinon on renvoie une erreur (mauvaise clef ou fichier pas chiffré).

### L'affichage (`affichage.c`)

Chaque type de message a sa couleur : magenta pour les titres, jaune pour les conseils, vert quand ça a marché, rouge pour les erreurs (écrites sur `stderr`). Les couleurs ne s'affichent que dans un vrai terminal (`isatty`). Dans les tests ou avec une redirection, il n'y a pas de codes de couleur.

## 4. La signature (phase 4)

Signer un fichier permet de prouver qu'il vient bien de la personne qui a la clef privée, et qu'il n'a pas été modifié. Je ne signe pas tout le fichier, ce serait trop long avec des blocs de 4 octets. Je signe seulement son empreinte SHA-256, qui fait toujours 32 octets.

Mes fichiers pour cette partie :
- `hash/digest.c` : calcule l'empreinte d'un texte ou d'un fichier ;
- `hash/sign.c` : signe une empreinte et vérifie une signature ;
- `shell/cmd_sign.c` : les commandes `signtext` et `verifysign`.

### Signer

1. On calcule le SHA-256 du fichier : 32 octets.
2. On le coupe en 8 blocs de 4 octets (32 / 4 = 8).
3. On chiffre chaque bloc avec `chiffrer_bloc` et la clef privée. Chaque résultat est écrit sur 8 octets, comme dans `crypt`. Ça fait 8 × 8 = 64 octets.
4. On écrit ces 64 octets en base64 dans le fichier de signature. Ça donne 88 caractères.

### Vérifier

1. On lit le fichier de signature et on le décode. Il doit faire exactement 64 octets, sinon la signature est invalide.
2. On déchiffre chaque bloc de 8 octets avec la clef publique.
3. On recalcule le SHA-256 du fichier et on compare avec les blocs obtenus. Si tout est pareil, la signature est valide.

Exemple avec la clef du sujet (N = 33, e = 3, d = 7) et un bloc de valeur 4 : on signe avec la clef privée, 4^7 mod 33 = 16. On vérifie avec la clef publique, 16^3 mod 33 = 4. On retrouve bien 4. Dans le vrai programme, N doit être plus grand que 2^32.

### Exemple

```text
diypg> newkeys alice sign
clef 'alice' (sign) a ete creer

diypg> signtext msg.txt alice msg.sig
'msg.txt' signe avec la clef 'alice' : signature dans 'msg.sig'

diypg> verifysign msg.txt msg.sig alice
signature valide : 'msg.txt' est intact et signe par la clef 'alice'
```

Si je change une lettre du fichier, `verifysign` répond :

```text
signature INVALIDE : 'msg.txt' a ete modifie ou la clef 'alice' n'est pas la bonne
```

### Clef d'un contact

`verifysign` accepte aussi `idcontact/idclef` (par exemple `zoe/signature`). La clef doit être de type `sign`.

### Chiffrer puis signer

Alice chiffre le message pour Bob, puis signe le fichier chiffré. Bob vérifie la signature, puis déchiffre.

```text
diypg> crypt msg.txt msg.enc bob
diypg> signtext msg.enc alice msg.sig
diypg> verifysign msg.enc msg.sig alice
diypg> uncrypt msg.enc msg.dec bob
```

Si le fichier chiffré est modifié, `verifysign` le voit avant le déchiffrement.

## 5. Limites

- Les blocs font 4 octets, donc **N doit être plus grand que 2^32**. Sinon `crypt` et `signtext` refusent avec « modulo N trop petit ».
- Le générateur de clefs (`newkeys`) donne maintenant des N très grands (plus de 10^15 d'après `test_keys_block`), donc ça marche avec les clefs générées. Mes tests utilisent quand même des clefs fixes pour ne pas dépendre du hasard.
- Pour `crypt` et `uncrypt`, le fichier est entièrement chargé en mémoire, donc un très gros fichier peut poser problème.
- Un fichier de signature fait 89 caractères (88 plus le retour à la ligne). `verifysign` refuse un fichier de signature de plus de 510 caractères.
- Les noms de fichiers ne peuvent pas contenir d'espace (la ligne est coupée sur les espaces).
- Une ligne fait au maximum 254 caractères.

## 6. Les tests

```
make build/test_interp && ./build/test_interp
make build/test_cmd_crypto && ./build/test_cmd_crypto
make build/test_file && ./build/test_file
make build/test_digest && ./build/test_digest
make build/test_sign && ./build/test_sign
make build/test_cmd_sign && ./build/test_cmd_sign
```

| Test | Ce qu'il vérifie |
|---|---|
| `test_interp` | le découpage en mots, la boucle, la ligne trop longue, la commande `help` |
| `test_cmd_crypto` | `crypt` et `uncrypt` (messages variés, mauvaise clef, clef de type `sign` refusée, erreurs), la conversion base64, des scénarios dans le shell |
| `test_file` | le chiffrement par blocs et le bourrage (de 0 à 9 octets, binaire, UTF-8, mauvaise clef) |
| `test_digest` | le SHA-256 de « abc » et du texte vide, un fichier, les erreurs |
| `test_sign` | signer et vérifier, texte ou fichier modifié, mauvaise clef, signature abîmée, clef trop petite |
| `test_cmd_sign` | `signtext` et `verifysign` : fichier intact, modifié, mauvaise clef, type de clef, `contact/clef`, erreurs, chiffrer puis signer puis vérifier puis déchiffrer |

Les tests utilisent des clefs fixes plus grandes que 2^32 et pas des clefs générées, pour ne pas dépendre du générateur.