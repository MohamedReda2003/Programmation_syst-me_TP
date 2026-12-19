# Compte rendu — TP de synthèse « Ensea in the Shell »

**2ᵉ année – Majeure Informatique · ENSEA**
**Auteur :** Mohamed Reda
**Dépôt :** https://github.com/MohamedReda2003/Programmation_syst-me_TP
**Sujet :** [`EnseaSH.pdf`](EnseaSH.pdf) (C. Barès, N. Papazoglou)

## 1. Objectif

Réaliser un micro-shell, `enseash`, qui lance des commandes et affiche des informations sur leur exécution : code de sortie ou signal, et temps d'exécution.

## 2. Organisation du dépôt

Une question = un dossier, avec le code, un `README.md` (procédure détaillée), les captures d'écran (`images/`) et le binaire `enseash`.

```text
Programmation_syst-me_TP/
├── EnseaSH.pdf
├── question_1/   message.c
├── question_2/   main.c  messages2.c
├── question_3/   main.c  messages3.c
├── question_4/   main.c  messages4.c
├── question_5/   main.c  messages5.c
├── question_6/   main.c  messages6.c
└── question_7/   main.c  messages7.c   (non complète)
```

Chaque question reprend le code de la précédente et lui ajoute une fonctionnalité. `main.c` contient la boucle principale et inclut `messagesN.c`, qui contient les fonctions.

## 3. Compilation et exécution

Depuis le dossier de la question voulue (exemple pour la question 6) :

```bash
cd question_6
gcc messages6.c -o enseash
./enseash
```

Pour la question 1, le fichier source est `message.c`. Pour les questions 2 à 6, on compile `messagesN.c`.

## 4. Conventions respectées

- Code, noms de variables, fonctions et commentaires en anglais.
- Constantes nommées (`BUFFER_SIZE`, `PROMPT_SIZE`, `MAX_ARGS`, `NS_PER_MS`, etc.), pas de nombres « magiques ».
- Entrées/sorties avec `read` et `write` : pas de `printf`. `snprintf` sert uniquement à formater le prompt dans un tampon, qui est ensuite écrit avec `write`.
- Fonctions de chaînes `strn…` (`strnlen`, `strncmp`).
- Pas d'appel à `system`.
- Découpage en fonctions courtes et nommées ; vérification des appels système (`check_syscall`).

## 5. Détail par question

### Question 1 — Message d'accueil et prompt

**Fichier :** `question_1/message.c`

**Objectif.** Afficher un message d'accueil, puis un prompt, et lire ce que tape l'utilisateur.

**Démarche.**

1. Les textes sont stockés dans deux chaînes : `welcome_msg` (« Bienvenue dans le Shell ENSEA. / Pour quitter, tapez 'exit'. ») et `prompt` (`enseash % `).
2. L'affichage se fait avec `write(STDOUT_FILENO, msg, strlen(msg))` et non `printf`, comme demandé : `write` est un appel système direct, non bufferisé, qui se combine proprement avec `read`.
3. Le message d'accueil est écrit **une seule fois**, avant la boucle. Le prompt est écrit **à chaque tour** de la boucle `while (1)`.
4. `read(STDIN_FILENO, buffer, BUFFER_SIZE - 1)` bloque jusqu'à ce que l'utilisateur valide avec Entrée. Il remplit `buffer` (1024 octets) et retourne le nombre d'octets lus. On lit au plus `BUFFER_SIZE - 1` octets pour garder une place pour le `\0` final.
5. `read` ne place pas de `\0` : la ligne lue contient le `\n` d'Entrée. On remplace ce `\n` par `\0` pour obtenir une vraie chaîne C. Si le dernier caractère n'est pas un `\n`, le `\0` est placé juste après les octets lus.

**Résultat.** À ce stade, le shell affiche le prompt et lit les lignes, mais ne les exécute pas encore.

```text
Bienvenue dans le Shell ENSEA.
Pour quitter, tapez 'exit'.
enseash %
```

![Question 1](question_1/images/commands.png)

### Question 2 — Exécution d'une commande simple (REPL)

**Fichier :** `question_2/messages2.c`

**Objectif.** Exécuter la commande saisie (sans argument) puis revenir au prompt : c'est la boucle **R**ead – **E**val – **P**rint – **L**oop.

**Démarche.**

1. **Organisation du code.** Le code est découpé en fonctions : `print_stdout` et `print_stderr` (enveloppes de `write` vers la sortie standard et la sortie d'erreur, avec `strnlen` pour la longueur), `read_command` et `execute_simple_command`. Les messages sont des constantes (`WELCOME_MSG`, `PROMPT`, `ERR_FORK_MSG`, `ERR_EXEC_MSG`).
2. **Lecture.** `read_command` lit la ligne, supprime le `\n` final (et un éventuel espace final) et retourne le nombre d'octets lus. Une ligne vide est ignorée : on revient directement au prompt sans rien lancer.
3. **Pourquoi `fork`.** `exec` *remplace* le programme courant par la commande. Si le shell appelait `exec` directement, il disparaîtrait après la première commande. Il faut donc créer un **processus fils** avec `fork()` qui, lui, sera remplacé.
4. **Dans le fils** (`pid == 0`) : `execlp(command, command, (char *)NULL)`.
   - `l` : les arguments sont passés en liste ; ici seul `argv[0]` est donné, d'où l'absence d'argument.
   - `p` : la commande est recherchée dans les dossiers du `PATH` (on peut taper `ls` et non `/bin/ls`).
   - `execlp` ne retourne que si elle échoue (commande introuvable) : on affiche alors un message sur `stderr` et le fils se termine avec `exit(EXIT_FAILURE)`. Sans ce `exit`, le fils continuerait à exécuter la boucle du shell.
5. **Dans le père** (`pid > 0`) : `wait(&status)` bloque jusqu'à la fin du fils. Le prompt n'est réaffiché qu'après, ce qui évite que le prompt apparaisse avant la sortie de la commande.
6. **Cas d'erreur.** Si `fork` retourne une valeur négative, un message d'erreur est écrit sur `stderr` et le shell continue.

**Limite à ce stade.** Seules les commandes sans argument fonctionnent.

![Question 2](question_2/images/command_prompt.png)

### Question 3 — Sortie du shell (`exit` et Ctrl+D)

**Fichier :** `question_3/messages3.c`

**Objectif.** Quitter proprement avec la commande `exit` ou avec **Ctrl+D**, en affichant `Bye bye...`.

**Démarche.**

1. **Ctrl+D** n'envoie pas un signal : il signale une **fin de fichier (EOF)** sur l'entrée standard. Dans ce cas, `read` retourne **0** (et non un nombre positif). C'est ce retour qu'on teste, et non un caractère particulier.
2. **`exit`** n'est pas un programme du système : c'est une commande **interne** du shell. On la détecte avant tout `fork`, en comparant la ligne saisie à la constante `EXIT_CMD` avec `strncmp(command, EXIT_CMD, BUFFER_SIZE) == 0`. `strncmp` avec une taille maximale évite de lire au-delà du tampon.
3. Ces deux tests sont regroupés dans la fonction `should_exit(bytes_read, command)`, qui retourne 1 pour quitter et 0 pour continuer. Sur EOF, elle écrit aussi un retour à la ligne pour que `Bye bye...` ne soit pas collé au prompt.
4. Dans `main`, juste après la lecture, si `should_exit` renvoie vrai, on affiche `BYE_MSG` et on sort de la boucle avec `break`, puis `main` retourne `EXIT_SUCCESS`.
5. Le reste de la boucle est inchangé : si la ligne n'est pas vide, on exécute la commande avec `execute_simple_command`.

```text
enseash % exit
Bye bye...
```

![Question 3](question_3/images/command_prompt.png)

### Question 4 — Code de retour ou signal dans le prompt

**Fichier :** `question_4/messages4.c`

**Objectif.** Afficher dans le prompt comment s'est terminée la commande précédente : `[exit:N]` (terminaison normale, code `N`) ou `[sign:N]` (tuée par le signal `N`).

**Démarche.**

1. **Récupération du statut.** `execute_simple_command` retourne maintenant la valeur `status` remplie par `wait(&status)`. Cet entier encode à la fois le type de fin et sa valeur ; on ne le lit pas directement mais avec les macros de `<sys/wait.h>` :
   - `WIFEXITED(status)` : vrai si le fils s'est terminé normalement ; `WEXITSTATUS(status)` donne alors le code de retour.
   - `WIFSIGNALED(status)` : vrai si le fils a été tué par un signal ; `WTERMSIG(status)` donne le numéro du signal.
2. **Construction du prompt.** `display_prompt` utilise `snprintf` dans un tampon `prompt_buffer` de `PROMPT_SIZE` (64) octets, avec les formats `EXIT_PROMPT_FMT` (`"enseash [exit:%d] %% "`) et `SIGN_PROMPT_FMT` (`"enseash [sign:%d] %% "`). `%%` produit un `%` littéral. `snprintf` ne déborde jamais du tampon, puis le résultat est envoyé avec `print_stdout` (donc avec `write`).
3. **Premier prompt.** Tant qu'aucune commande n'a été exécutée, il n'y a pas de statut à afficher : un indicateur `has_executed` (`NO_COMMAND_EXECUTED` / `COMMAND_EXECUTED`) permet d'afficher le prompt de base `enseash % `.
4. **Vérification des appels système.** Ajout de `check_syscall(status, contexte)` : si un appel (`write`, `read`, `fork`, `wait`) retourne `SYSCALL_ERROR` (-1), `perror` affiche l'erreur et le programme s'arrête avec `EXIT_FAILURE`. Les valeurs « magiques » (`-1`, `0` pour le fils, etc.) sont remplacées par des constantes nommées (`SYSCALL_ERROR`, `CHILD_PID`, `SHELL_CONTINUE`, `SHELL_EXIT`).
5. **Dans le fils**, l'échec de `execlp` est signalé avec `perror("execlp")` puis `exit(EXIT_FAILURE)` : la commande introuvable donne donc `[exit:1]`.

**Test.** Une commande réussie donne `[exit:0]`. Une commande longue interrompue avec Ctrl+C donne `[sign:2]` (SIGINT) ; tuée avec `kill -9` depuis un autre terminal, elle donne `[sign:9]`.

```text
enseash % fortune
…
enseash [exit:0] % sleep
…
enseash [exit:1] %
```

![Question 4](question_4/images/command_prompt.png)

### Question 5 — Temps d'exécution

**Fichier :** `question_5/messages5.c`

**Objectif.** Ajouter au prompt la durée d'exécution de la commande : `[exit:0|12ms]` ou `[sign:2|12ms]`.

**Démarche.**

1. **Mesure avec `clock_gettime`.** On lit l'heure dans deux variables `struct timespec` (secondes + nanosecondes) : `start_time` **avant** le `fork`, `end_time` **après** le `wait`. L'intervalle mesuré couvre donc toute la vie de la commande, y compris la création du processus et le lancement du programme.
2. **Horloge choisie : `CLOCK_MONOTONIC`.** Elle ne fait qu'avancer et n'est pas modifiée si l'heure système est changée (NTP, changement manuel), contrairement à `CLOCK_REALTIME`. C'est la bonne horloge pour mesurer une durée.
3. **Conversion en millisecondes.** `compute_elapsed_ms(start, end)` calcule :
   `(end.tv_sec − start.tv_sec) × 1000 + (end.tv_nsec − start.tv_nsec) / 1 000 000`
   avec les constantes `MS_PER_SEC` et `NS_PER_MS`. La partie nanosecondes peut être négative (par exemple 1,9 s → 2,1 s), mais la somme reste correcte.
4. **Structure `CommandResult`.** Pour ne pas multiplier les paramètres, le résultat d'une commande est regroupé dans une structure : `has_executed`, `wait_status`, `elapsed_ms`. `execute_simple_command` retourne cette structure, et `main` la conserve dans `last_result` pour l'afficher au prompt suivant.
5. **Prompt.** `display_prompt(CommandResult)` utilise les formats `"enseash [exit:%d|%ldms] %% "` et `"enseash [sign:%d|%ldms] %% "` : le `%ld` reçoit la durée (type `long`).
6. **Erreurs.** Les deux appels à `clock_gettime` sont vérifiés avec `check_syscall`.
7. **Détail de compilation.** `#define _POSIX_C_SOURCE 200809L` en tête de fichier est nécessaire pour que `gcc` expose `clock_gettime` dans `<time.h>`.

**Test.** `sleep 1` affiche une durée d'environ 1000 ms ; une commande très courte comme `ls` affiche quelques ms ou `0ms`.

![Question 5](question_5/images/command_prompt.png)

### Question 6 — Commandes avec arguments

**Fichier :** `question_6/messages6.c`

**Objectif.** Exécuter des commandes complexes comme `hostname -i` ou `fortune -s osfortune`.

**Démarche.** Il faut transformer la ligne saisie en un tableau d'arguments, puis le donner à `exec`.

1. **Le problème.** `execlp(command, command, NULL)` suppose une liste d'arguments connue à la compilation : impossible avec une ligne saisie à l'exécution. On utilise la variante **`execvp(argv[0], argv)`** : `v` = les arguments sont passés dans un **tableau** (`vector`), `p` = recherche dans le `PATH`. Ce tableau doit se terminer par `NULL`.
2. **Découpage : `parse_arguments(command_line, argv, max_args)`.** La ligne est découpée **sur place**, sans copie :
   - on parcourt la ligne caractère par caractère (`index`, borné par `strnlen`) ;
   - chaque délimiteur (espace ou tabulation, testés par `is_delimiter`) est remplacé par `\0`, ce qui termine le mot précédent ;
   - au premier caractère non délimiteur d'un mot, on enregistre son adresse dans `argv[argc]` et on incrémente `argc` ;
   - on saute le reste du mot jusqu'au prochain délimiteur ;
   - à la fin, `argv[argc] = NULL`.
   Exemple : `"hostname -i"` devient `"hostname\0-i\0"` avec `argv[0]` → `hostname`, `argv[1]` → `-i`, `argv[2]` → `NULL`.
3. **Limite du tableau.** La boucle s'arrête à `max_args - 1` arguments (`MAX_ARGS` = 64) pour toujours garder une case libre pour le `NULL` final. Les espaces multiples, ou en début et fin de ligne, sont gérés par la boucle sur les délimiteurs.
4. **Fonction d'exécution.** `execute_command(argv)` reprend `execute_simple_command` de la question 5 (`fork`, `execvp` dans le fils, `wait` dans le père, mesure du temps, remplissage de `CommandResult`) en remplaçant `execlp` par `execvp`.
5. **Adaptation de `exit` et de `main`.**
   - `main` traite d'abord l'EOF (Ctrl+D : `read` retourne 0), puis appelle `parse_arguments`.
   - `should_exit` compare maintenant `argv[0]` (le premier mot) à `exit`, et vérifie que le pointeur n'est pas `NULL` (cas d'une ligne ne contenant que des espaces).
   - `execute_command` n'est appelée que si `argc > NO_ARGS`, donc les lignes vides ou composées uniquement d'espaces sont ignorées.
6. **Prompt et temps.** Le prompt `[exit:N|Tms]` / `[sign:N|Tms]` est inchangé par rapport à la question 5.

```text
enseash % hostname -i
10.10.2.245
enseash [exit:0|3ms] % fortune -s osfortune
…
```

![Question 6](question_6/images/command_prompt.png)

### Question 7 — Redirections `<` et `>` (⚠️ non complète)

**Fichiers :** `question_7/main.c`, `question_7/messages7.c`

**Objectif.** Gérer les redirections de l'entrée standard (`<`) et de la sortie standard (`>`), par exemple `ls > filelist.txt` puis `wc -l < filelist.txt`.

**État d'avancement : cette question n'est pas terminée.** Elle n'est pas validée par des tests et ne dispose ni de README ni de capture d'écran.

**Ce qui est en place.**

1. **Structure `Redirections`** : elle contient les chemins `input_file` (pour `<`) et `output_file` (pour `>`), avec les constantes `REDIR_IN_TOKEN`, `REDIR_OUT_TOKEN`, `FILE_PERMISSIONS` (`0644`) et un code `REDIR_SYNTAX_ERROR` pour signaler une erreur de syntaxe (par exemple un `>` sans nom de fichier, message `SYNTAX_ERR_MSG`).
2. **Réutilisation de la question 6** : `messages7.c` inclut `messages6.c` (découpage des arguments, prompt, mesure du temps) et redéfinit seulement ce qui change.
3. **`execute_command(argv, redir)`** : même schéma que la question 6 (`fork`, `execvp`, `wait`, mesure du temps), avec un appel à `apply_redirections(redir)` dans le fils, **avant** `execvp`. C'est le bon endroit : la redirection du fils ne modifie pas l'entrée et la sortie du shell lui-même.
4. **Boucle principale (`main.c`)** : après `parse_arguments`, elle appelle `extract_redirections(argv, &argc, &redir)` pour retirer de `argv` les symboles `<`, `>` et les noms de fichiers, puis lance la commande si des arguments restent.



## 6. Récapitulatif

| Q. | Fonctionnalité | Appels / notions clés | Statut |
|----|----------------|-----------------------|--------|
| 1 | Message d'accueil + prompt | `write`, `read`, `strlen` | ✅ |
| 2 | REPL, commande simple | `fork`, `execlp`, `wait` | ✅ |
| 3 | `exit` et Ctrl+D | EOF (`read` = 0), `strncmp` | ✅ |
| 4 | Code de sortie / signal | `WIFEXITED`, `WEXITSTATUS`, `WIFSIGNALED`, `WTERMSIG`, `snprintf` | ✅ |
| 5 | Temps d'exécution | `clock_gettime`, `CLOCK_MONOTONIC`, `struct timespec` | ✅ |
| 6 | Commandes avec arguments | `execvp`, découpage de `argv` | ✅ |
| 7 | Redirections `<` et `>` | `open`, `dup2` | ⚠️ non complète |

## 7. Limites connues

- Redirections `<` et `>` non terminées (question 7) ; pas de pipes (`|`) ni d'exécution en arrière-plan (`&`).
- Pas de gestion des guillemets dans la ligne de commande : le découpage se fait uniquement sur les espaces et tabulations.
- Ligne de commande limitée à 1023 caractères et 63 arguments.
