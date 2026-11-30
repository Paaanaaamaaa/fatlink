# fatlink

A small utility that turns any URL into a much longer one.

The original URL is embedded (base64 + CRC32) and the rest of the link is filled with path segments and query parameters. Anyone with `fatlink` can recover the original.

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
# Encode (default 2×)
./build/fatlink "https://example.com/a?b=c"

# Custom multiplier (supports k / m suffixes)
./build/fatlink -x 3000 "https://reddit.com"
./build/fatlink -x 10k  "https://hello.com"
./build/fatlink -x 1m   "https://discord.com/"

# Write output to a file
./build/fatlink -x 1m -o fat.txt "https://example.com"

# Custom base URL
./build/fatlink -b "https://mysite.dev" -x 200 "https://example.com"

# Decode
./build/fatlink -d "https://fatlink.example/~F1...."
./build/fatlink -d -f fat.txt
```

## Options

| Flag | Description |
|------|-------------|
| `-x MULT` | Length multiplier (default: 2). Accepts `k` / `m` suffixes |
| `-o FILE` | Write the fat link to a file |
| `-b BASE` | Base URL prefix (default: `https://fatlink.example`) |
| `-d`      | Decode mode |
| `-f FILE` | Read a fat link from a file (decode mode) |

## License

MIT
