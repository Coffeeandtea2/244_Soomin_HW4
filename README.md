# Strings, Patterns, and Regular Expressions — Workshop Homework

Course: *Computer Architecture and Operating Systems* (HSE, Faculty of Computer Science).

## Task

Write a program that takes three command-line arguments:

- `argv[1]` — a regular expression;
- `argv[2]` — the text;
- `argv[3]` — a replacement string.

The program finds all occurrences of the regular expression in the text and
replaces every one of them with the replacement string. The updated text is
stored in a separate buffer and printed to the console.

## Implementation notes

- Uses the POSIX regex API (`regcomp` / `regexec` from `<regex.h>`) with
  extended regular expression syntax (`REG_EXTENDED`).
- The output is built in a buffer that is grown on demand with `realloc`, so
  there is no fixed size limit and the replacement may be longer than the match.
- Empty matches (e.g. the pattern `a*`) are handled by copying one character
  and advancing by one, which prevents an infinite loop.
- After the first match, `REG_NOTBOL` is used so that the `^` anchor only
  matches the true start of the text.

## Build

```sh
gcc -Wall -Wextra -o regex_replace regex_replace.c
```

## Usage

```sh
./regex_replace <regex> <text> <replacement>
```

### Examples

```sh
$ ./regex_replace "cat" "the cat sat on the cat mat" "dog"
the dog sat on the dog mat

$ ./regex_replace "[0-9]+" "order 12 and 345 please" "#"
order # and # please

$ ./regex_replace "cat|dog" "a cat and a dog" "pet"
a pet and a pet
```
