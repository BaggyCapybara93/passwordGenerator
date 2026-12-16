# Password Generator

A simple C++ password generator

---

## Usage

```bash
./PasswordGenerator [options]
```

### Options

| Option | Description |
|--------|-------------|
| `--length N` | Set desired password length (default: 12) |
| `--mutate PASSWORD` | Generate mutations of a supplied password |
| `--fake-credentials` | Generate synthetic username, email, and password records |
| `--count N` | Number of synthetic credential records to generate |
| `--format F` | Credential output format: `csv` or `json` |
| `--username-style S` | Username style: `first.last`, `initiallast`, `firstlastnumber`, or `random` |
| `--first-names-file F` | Path to a first-name wordlist |
| `--last-names-file F` | Path to a last-name wordlist |
| `--domains-file F` | Path to an email-domain wordlist |
| `--domain D` | Use one email domain for synthetic credentials |
| `--no-uppercase` | Disable uppercase requirement |
| `--no-lowercase` | Disable lowercase requirement |
| `--no-digits` | Disable digit requirement |
| `--no-special` | Disable special character requirement |
| `--no-color` | Disable colored output |
| `--quiet` | Print only generated passwords to standard output |
| `--advanced` | Show detailed offline-attack estimates |
| `--age-days N` | Add an unchanged-password estimate in advanced mode |
| `--num-passwords N` | Number of passwords to generate (default: 1) |
| `--unique` | Ensure passwords in a batch are distinct |
| `--preset NAME` | Use a built-in or custom preset |
| `--preset-file F` | Load custom presets from an INI-style file |
| `--seed N` | Use deterministic seed for random generation |
| `--custom-chars S` | Custom character pool (e.g., `"abcXYZ123!@#"`) |
| `--exclude-chars S` | Characters to exclude from default pools (e.g., `"!@#$"`) |
| `--no-ambiguous` | Exclude ambiguous characters (0/O, 1/l/I) |
| `--blacklist S` | Comma-separated list of passwords to blacklist (e.g., `{pass1,pass2,pass3}`) |
| `--wordlist-file F` | Path to wordlist file |
| `--blacklist-file F` | Path to blacklist file |
| `--min-entropy N` | Set minimum entropy threshold in bits (default: 0 means no minimum) |
| `--honey-password` | Generate a weak password designed to be compromised |
| `--guesses-per-second N` | Set brute-force guesses per second (default: 1e9) |
| `--save-file F` | Create a private file for generated passwords; fails if the file already exists |
| `--save-only` | Save output without printing generated secrets; requires `--save-file` |
| `--help`, `-h` | Show this help message and exit |
| `--version`, `-v` | Show the application version and exit |

---

## Examples

### Mutate a password

```bash
./PasswordGenerator --mutate "examplePassword" --num-passwords 5 --unique
```

Mutation mode produces one-step variants through case changes, leetspeak substitutions, digit or symbol additions, and reversal. It supports `--num-passwords`, `--unique`, `--seed`, `--quiet`, `--no-color`, and `--save-file`.

### Generate synthetic credentials

```bash
./PasswordGenerator --fake-credentials --count 25 --preset web --unique
```

Credential mode emits `username`, `email`, and `password` fields as CSV by default. Use JSON when a test fixture needs it:

```bash
./PasswordGenerator --fake-credentials --count 10 --format json --username-style firstlastnumber
```

It uses a small set of fictional fallback names and reserved test domains. Supply separate wordlists to tailor a fixture while keeping its data synthetic:

```bash
./PasswordGenerator --fake-credentials --count 25 \
  --first-names-file examples/credential-wordlists/first-names.txt \
  --last-names-file examples/credential-wordlists/last-names.txt \
  --domains-file examples/credential-wordlists/domains.txt \
  --username-style first.last --format csv
```

Use `--domain example.test` when every record should share one domain. Usernames are unique within a batch; `--unique` also makes the generated passwords distinct. Credential mode supports normal password policy options, presets, `--seed`, and `--save-file`.

### Generate multiple passwords without special characters

```bash
./PasswordGenerator --length 32 --no-special --num-passwords 5
```

### View advanced security estimates

```bash
./PasswordGenerator --preset web --advanced --age-days 730
```

Advanced mode reports the expected cracking time and estimated compromise chances after 90, 180, and 365 days of continuous offline guessing at the configured `--guesses-per-second` rate. `--age-days` adds a specific unchanged-password horizon.

These estimates assume the password was sampled uniformly from the displayed output space and an attacker can guess continuously without other defenses. They do not estimate exposure from phishing, reuse, or a breach that reveals the password directly.

### Use a preset

```bash
./PasswordGenerator --preset web
./PasswordGenerator --preset legacy
./PasswordGenerator --preset pin
```

| Preset | Settings |
|--------|----------|
| `web` | 16 characters with uppercase, lowercase, digits, and special characters |
| `legacy` | 12 characters with uppercase, lowercase, and digits |
| `pin` | Six digits |

Explicit options override preset values, so `--preset web --length 24` generates a 24-character web-style password. Presets are unavailable in honey-password mode.

### Use a custom preset

```bash
./PasswordGenerator --preset high-security --preset-file examples/custom-presets.ini
```

Custom presets use INI-style sections. Each key is optional; a custom preset starts from the standard defaults. The supported keys are `length`, `num_passwords`, `unique`, `require_uppercase`, `require_lowercase`, `require_digits`, `require_special`, `custom_chars`, `exclude_chars`, `exclude_ambiguous`, `min_entropy`, and `guesses_per_second`.

```ini
[high-security]
length = 24
require_uppercase = true
require_lowercase = true
require_digits = true
require_special = true
exclude_ambiguous = true
min_entropy = 100
```

See [examples/custom-presets.ini](examples/custom-presets.ini) for complete examples. When a custom preset has the same name as a built-in preset, the custom definition is used. Explicit command-line options override either type of preset.

### Generate a unique batch

```bash
./PasswordGenerator --length 24 --num-passwords 10 --unique
```

`--unique` rejects requests that exceed the number of valid passwords available under the selected character and blacklist settings. It is unavailable in honey-password mode.

### Use a custom character pool

```bash
./PasswordGenerator --length 16 --custom-chars "abcXYZ123!@#"
```

### Exclude specific characters from default pools

```bash
./PasswordGenerator --length 16 --exclude-chars "!@#$"
```

### Exclude ambiguous characters

```bash
./PasswordGenerator --length 16 --no-ambiguous
```

### Blacklist weak/common passwords

```bash
./PasswordGenerator --length 12 --blacklist "{weak123,default,password}"
```

### Use a blacklist file

```bash
./PasswordGenerator --length 16 --blacklist-file "blacklist.txt"
```

When an input file is explicitly specified, it must exist and be readable. An empty blacklist file is allowed; an empty wordlist file is rejected. `--wordlist-file` requires `--honey-password`.

### Generate deterministic passwords for testing

```bash
./PasswordGenerator --length 16 --seed 42
```

### Generate passwords with minimum entropy requirement

```bash
./PasswordGenerator --length 24 --min-entropy 80
```

### Generate a weak honey password

```bash
./PasswordGenerator --honey-password
```

Honey-password mode uses `--length`, `--num-passwords`, `--seed`, `--wordlist-file`, output options, and `--save-file`. It does not support character-pool options, blacklists, brute-force-rate estimates, or a minimum entropy requirement.

### Customize guesses per second for entropy calculations

```bash
./PasswordGenerator --length 24 --min-entropy 80 --guesses-per-second 1e8
```

### Save passwords to a file

```bash
./PasswordGenerator --length 16 --num-passwords 10 --save-file "my_passwords.txt"
```

The file is created with access limited to the current user. Existing files, including symbolic links, are never overwritten. Choose a new path for each run.

Add `--save-only` to suppress generated output on stdout. Without it, passwords are also printed and can be exposed through terminal history, logs, or pipes. Length is limited to 4096 characters and batch size to 100,000 records.

### Pipe passwords into another command

```bash
./PasswordGenerator --quiet --num-passwords 5 | tee passwords.txt
```

In quiet mode, stdout contains one password per line. Errors are written to stderr.

Exit status is `0` for successful generation or help, `2` for invalid arguments or settings, and `1` for generation or file-saving failures.

---

## Minimum Entropy Feature

The minimum entropy feature checks the number of valid passwords available under the selected settings before generation. Passwords are sampled uniformly from that valid set, and generation stops with an error if the available set is below the requested threshold.

### What is Entropy?

The reported search-space entropy is `log2(number of valid passwords)`. It accounts for password length, the filtered character pool, enabled character requirements, and blacklisted passwords. It describes the generator's output space; it does not estimate the strength of a password chosen by a person or model real-world attack conditions. To keep generation bounded, the program reports an error if it cannot find an allowed password within one million attempts.

Honey passwords are intentionally weak, so the program labels them as such and does not display a character-pool entropy estimate.

### Usage

```bash
./PasswordGenerator --min-entropy N
```

Where `N` is the minimum search-space entropy threshold in bits.

### Examples

```bash
./PasswordGenerator --min-entropy 60
./PasswordGenerator --length 24 --min-entropy 80
./PasswordGenerator --length 32 --no-special --min-entropy 70
```

### Security Guidelines

- **40-60 bits**: Moderate security - suitable for low-risk applications
- **60-80 bits**: Good security - recommended for most applications
- **80+ bits**: Strong security - recommended for high-security applications
- **128+ bits**: Maximum security - recommended for cryptographic keys

---

## Randomness

By default, generated passwords use the operating system's cryptographic random-number generator (`/dev/urandom` on Unix-like systems and `BCryptGenRandom` on Windows). The `--seed` option intentionally switches to deterministic generation for testing and should not be used for real passwords.

---

## Blacklist Feature

The blacklist feature removes specific passwords from the output space. Generation continues until it samples a password that is not blacklisted.

For `--custom-chars`, the provided characters form the allowed pool. Enabled uppercase, lowercase, digit, and special requirements mean the output must contain at least one character from each corresponding group. Special characters are printable ASCII punctuation.

### Format

```
{password1,password2,password3}
```

### Examples

```bash
./PasswordGenerator --blacklist "{weak123,default,password}"
./PasswordGenerator --length 16 --blacklist "{admin123,root,password123}"
```
---

## Building

```bash
mkdir build && cd build
cmake ..
make
```
