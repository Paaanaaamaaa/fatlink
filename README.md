# fatlink

Turn any short link into an absurdly long one. The opposite of a URL shortener.

Fully lossless and fully offline: anyone with fatlink can turn the fat link
back into the original URL. No server, no shared state.

## Build

    make

## Use

    fatlink "https://example.com/a?b=c"              # 200x (default)
    fatlink -x 4000 "https://example.com"            # 4000x longer
    fatlink -x 10k  "https://example.com"            # 10,000x (k, m, g suffixes)
    fatlink -x 10g -s "https://example.com"          # just print the size
    fatlink -x 1m -o fat.txt "https://example.com"   # write to a file
    fatlink -d "<fat link>"                          # decode (arg, -f FILE, or stdin)

Multiplier range: 1 to 10,000,000,000. Always quote the URL.

## Link format (v1)

    <base>/~F1.<base64url(url)>.<crc32 hex>~/word/word/...?key=hex&...

Everything after the closing `~` is padding and ignored by the decoder.
