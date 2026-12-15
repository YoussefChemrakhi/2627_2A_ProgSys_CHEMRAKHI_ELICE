# TP de synthèse – Ensea in the Shell (enseash)

Binôme : Youssef CHEMRAKHI – ELICE
2A Majeure Informatique – Programmation système

Le but du TP est de coder un micro shell, `enseash`, qui lance des commandes et affiche des infos sur leur exécution (code de retour, signal, temps).

On a fait un fichier par question (`q1_enseash.c`, `q2_enseash.c`...) et un commit à la fin de chaque question.

## Compilation et lancement

```
gcc -Wall -Wextra -o enseash q6_enseash.c
./enseash
```

(remplacer `q6` par le numéro de la question à tester)

## Contraintes qu'on a respectées

- pas de `printf` : tous les affichages passent par `write`
- pas de `system` : on lance les commandes avec `fork` + `execlp` + `wait`
- fonctions `strn...` pour les chaînes (`strnlen`, `strncmp`)
- constantes avec des `#define`, pas de nombres en dur dans le code
- on teste le retour des appels système (`read`, `write`, `fork`, `wait`, `clock_gettime`) et on quitte avec `perror` si ça échoue
- code et commentaires en anglais

## Q1 – Message d'accueil

On affiche le message d'accueil puis le prompt `enseash % `.
On a fait une fonction `write_message` qui calcule la longueur du texte avec `strnlen` et l'écrit sur `STDOUT_FILENO` avec `write`. Elle est réutilisée dans toutes les questions suivantes.

## Q2 – Exécution d'une commande simple (REPL)

Le shell tourne dans une boucle `while (1)` : prompt, lecture, exécution, retour au prompt.

- **Lecture** (`read_command`) : on lit l'entrée standard avec `read`. Il faut rajouter le `'\0'` à la fin de la chaîne et enlever le `'\n'` de la touche Entrée, sinon `execlp` cherche une commande `"date\n"` qui n'existe pas.
- **Exécution** (`execute_command`) : on fait un `fork`. Le fils appelle `execlp`, qui remplace son code par celui de la commande (cherchée dans le PATH). Le père attend la fin du fils avec `wait`, puis réaffiche le prompt.
- Si `execlp` échoue (commande inconnue), le fils affiche `Command not found` et fait `exit`. Sans ce `exit`, le fils continuerait la boucle et on aurait deux shells.

On ne peut pas appeler `execlp` directement dans le shell sinon le shell est remplacé par la commande et disparaît, d'où le `fork` avant.

Tests : `date`, `ls`, `fortune`, et une commande qui n'existe pas.

## Q3 – Sortie avec `exit` ou Ctrl+D

- Ctrl+D envoie une fin de fichier : `read` renvoie alors 0. On a donc modifié `read_command` pour qu'elle renvoie le nombre d'octets lus, et on sort de la boucle (`break`) quand c'est 0.
- Pour `exit`, on compare la commande avec `strncmp` (fonction `is_exit_command`). On ne peut pas comparer deux chaînes avec `==` en C, ça compare les adresses.
- Après la boucle, on affiche `Bye bye...`.

## Q4 – Code de retour ou signal dans le prompt

- On remplace `wait(NULL)` par `wait(&status)` pour récupérer comment le fils s'est terminé. `execute_command` renvoie maintenant ce `status`.
- La fonction `write_status_prompt` décode le status avec les macros de `sys/wait.h` :
  - `WIFEXITED` / `WEXITSTATUS` si le programme s'est terminé normalement → `enseash [exit:X] %`
  - sinon `WTERMSIG` pour le numéro du signal → `enseash [sign:X] %`
- Le prompt est construit avec `snprintf` dans un buffer puis affiché avec `write` (on n'affiche rien avec `snprintf`, donc pas de souci de mélange avec `write` comme avec `printf`).
- Le premier prompt reste `enseash % ` puisqu'aucune commande n'a encore été lancée.

Tests :

```
enseash % date
Tue Dec 15 09:20:11 CET 2026
enseash [exit:0] % false
enseash [exit:1] % cat
enseash [sign:9] % exit
Bye bye...
```

Pour le signal on a lancé `cat` dans enseash et fait `pkill -9 cat` depuis un autre terminal. Avec `pkill cat` (sans `-9`) on obtient `[sign:15]`.

## Q5 – Temps d'exécution

- On prend l'heure avant et après `execute_command` avec `clock_gettime(CLOCK_MONOTONIC, ...)` (fonction `get_time`, qui teste aussi le retour de `clock_gettime`).
- On utilise `CLOCK_MONOTONIC` parce qu'il avance toujours, même si l'heure du système change.
- `clock_gettime` remplit une `struct timespec` (secondes `tv_sec` + nanosecondes `tv_nsec`). La fonction `elapsed_ms` fait la différence et la convertit en millisecondes : `(diff_sec * 1000) + (diff_nsec / 1000000)`.
- Le temps est ajouté dans le prompt : `enseash [exit:0|10ms] %`.

Tests :

```
enseash % date
Tue Dec 15 11:02:40 CET 2026
enseash [exit:0|1ms] % fortune
Today is what happened to yesterday.
enseash [exit:0|4ms] %
```

## Q6 – Commandes avec arguments

- Avant, `ls -l` ne marchait pas car `execlp` cherchait un programme qui s'appelle `"ls -l"`.
- On découpe maintenant la commande en mots avec `strtok` (fonction `split_arguments`) : `"ls -l /tmp"` donne le tableau `{"ls", "-l", "/tmp", NULL}`. Le `NULL` à la fin est obligatoire pour `exec`.
- `strtok` modifie la chaîne (il remplace les espaces par des `'\0'`), donc `execute_command` prend maintenant un `char *` et plus un `const char *`.
- On remplace `execlp` par `execvp` : avec `execlp` il faut donner les arguments un par un, alors qu'ici on ne sait pas combien il y en aura. `execvp` prend directement le tableau (`v` pour vecteur, `p` pour la recherche dans le PATH).
- Le nombre max d'arguments est fixé par `MAX_ARGUMENTS`.

Tests :

```
enseash % hostname -I
10.10.2.245
enseash [exit:0|2ms] % sleep 2
enseash [exit:0|2002ms] % ls fichier_inexistant
ls: cannot access 'fichier_inexistant': No such file or directory
enseash [exit:2|1ms] % sleep 30
enseash [sign:9|3518ms] %
```

(pour le dernier test on a fait `pkill -9 sleep` depuis un autre terminal)

## Difficultés rencontrées

- Mise en place de git avec la clé SSH sur les PC de l'école (il faut rajouter la clé sur GitHub à chaque fois que le PC est réinitialisé).
- Comprendre que le code après `execlp` ne s'exécute que si `execlp` a échoué.
- Penser à enlever le `'\n'` lu par `read`.
- On ne peut pas tester le signal avec Ctrl+C car ça tue aussi le shell.
- Q6 : on avait oublié au début que `strtok` modifie la chaîne, et qu'il faut le `NULL` à la fin du tableau d'arguments.
