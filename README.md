# diypg
# DIYPG - Do It Yourself Privacy Guard

Projet de  la L3 Informatique (groupe 15) : Mini  GPG en  Langage C -- en utilisant le principe  RSA (simplifié).



## Résumé des differentres phase du projet 

| Phase | Contenu | État |
|---|---|---|
| 1 | Géneration de clefs RSA , chiffrement/déchiffrement  caractère par caractère, tableaux d'octets, fichiers, génération de clefs, conversion en b64 | rendu et terminé |
| 2 | chiffrement RSA par blocs de 4octets  avec la biblio GMP , échane de message et de clefs publiques | rendu et terminé  |
| 3| Interpreteur de commande et annuaire de clefs | rendu et terminé  |
| 4| hashage sha-256 , generation de clefs de signature , signature et verificationd integrité , | rendu et terminé  |
| 5 | authentificaton de clefs publiques via une blockchain   | rendu et terminé  |

## Organisation du dépôt

| Dossier | Contenu |
| :--- | :--- |
|`src\`| application principale --main-- et executable --diypg--|
| `common/` | `io_utils` : lecture/écriture de fichiers en binaire et  conversions d'octets |
| `rsa/` | chiffrement (octets et blocs), génération des clefs , sauvegarde et arithmétique   |
| `codec/` | conversion b64 pour l'encodage et le décodage des clés et des messages chiffrés |
| `shell/` | interpreteur de commandes et  l'annuaire de clés |
| `hash/` | hashage,  genéreation de digest  et signature/verification|
| `bc/` | registre blockchain et executable 'bc.main' |
| `tests/` |  testes unitaires et d'integration |
| `fournis/` | fichiers donnés dans le sujet, gardés tels quels |
| `Makefile/` | pour la compilation automatique |


## Compiler et tester

À la racine du projet :  

    make test  && make clean  #compile et execute l esemble des tests unitaires et d'integration    
   

Pour ne lancer qu'un test :

    make build/test_transaction
    ./build/test_transaction

Pour lancer l interpreteur de commande :

   make run 

Pour lancer le main de la blockchain:
  make bc_main && ./bc_main

Scénario de test pour essayer :
make run 
newkeys alice_crypt crypt
newkeys alice_sign sign
certify alice_crypt
certify alice_sign
revoke alice_crypt
quit #pour sortir 

puis  : pour la blockchain:

Option 2 : charger certif_requests.txt (appuyer sur Entrée)

Option 1 : ajouter une transaction NCK manuelle pour bob (CLE_BOB_123).

Option 3 : miner le Bloc (difficulté =3 ) 

Option 4 et 6 : vérifier le bloc miné et les soldes (INSTITUTION = 1025 tokens, émetteurs débités de 10, mineur récompensé de +5)

Option 7 : rechercher alice_crypt (REVOQUEE) puis CLE_BOB_123 (ACTIVE).

Option 8 : vérifier l'intégrité de la chaîne (OK).


## Choix techniques

* **Architecture modulaire ** : découpage  bibliothèques indépendantes (`common`, `rsa`, `codec` etc) compilées séparément via un `Makefile`
.
* **RSA et grands entiers ** : passage d'une implémentation `uint64`  à la bibliothèque **GMP**  pour le chiffrement par blocs de 4 octets


* **Preuve de trvail** = les difficultés ( phase 5) sont fixées à 3 zero hexa en tete du hash pour garantir un minage instantané 


* **Économie des tokens** : chaque nouvel utilisateur démarre avec `100` tokens, et pour l'institution c est `1000` tokens, l'émission d'une transaction coûte `10` tokens (versés à l'Institution) et le mineur tiré au sort reçoit `5` tokens par bloc validé.

* **Limites connues** :  les transactions saisies manuellement dans `bc_main` sont acceptées sans signature RSA complète afin de faciliter les tests unitaires /  clés calibrées pour un usage rapide ( simplifié)  non adaptées à un usage cryptographique.

## Utile à savoir 

* **Commandes de l'interprète (`./diypg`)** : taper `help` directement dans le terminal pour afficher la liste complète et la syntaxe des commandes.

* **Fichiers générés à l'exécution** :
  * `certif_requests.txt` : fichier texte généré par `certify` et `revoke` dans `./diypg`, puis importé dans `./bc_main` .








