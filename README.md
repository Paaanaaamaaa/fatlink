# fatlink
A useless thing i build


this is basically a small utility that turns any URL into a much longer one.


## Build

```sh
make
```

The binary is written to `build/fatlink`.

Optional GTK GUI:

```sh
make gui
```

Produces `build/fatlink-gui`.

## Usage

```sh
# Encode. 
./build/fatlink "https://example.com/a?b=c"

# Custom multiplier. It also supports prefixes like k and m
./build/fatlink -x 3000 "https://reddit.com"
./build/fatlink -x 10k  "https://hello.com"
./build/fatlink -x 1m   "https://discord.com/"

# you can write the output to a txt file
./build/fatlink -x 1m -o fat.txt "https://example.com"

# change the base url
./build/fatlink -b "https://mysite.dev" -x 200 "https://example.com"

# decode it with file or with link
./build/fatlink -d "https://fatlink.example/~F1...."
./build/fatlink -d -f fat.txt
```

## Options

| Flag | Description |
|------|-------------|
| `-x MULT` | Length multiplier. Also accepts `k` and `m` suffixes |
| `-o FILE` | Write the fat link to a file |
| `-b BASE` | Base URL prefix (default: `https://fatlink.example`) |
| `-d`      | Decode  |
| `-f FILE` | Read a fat link from a file (decode mode) |

