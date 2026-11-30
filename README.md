# fatlink
a useless thing.
you give it a link and it gives you back a a bigger link.  anyone
with fatlink can paste the bigger fat-link back in and get the original

## build

    make

binary ends up in `build/fatlink`. 

to use it: `./build/fatlink`

you can do `./build/fatlink "https://example.com/a?b=c"`. it will generate a link 2 times longer then original one. you can change the default value in `cli/args.c `

flags:
- `-x` : `./build/fatlink -x 3000 "https://reddit.com"` it will increase the link by 3000x
- it also supports suffixes like k for thousand like 3k, 5k, m for million. `./build/fatlink -x 10k "https://hello.com"`
- you can write the link to a file like `./build/fatlink -x 1m -o link.txt "https://discord.com/"` it will write it in link.txt
- and now if you have got a fatlink and want to get the original url back you can do `./build/fatlink -d "<link>"`
- decode also reads from a file (`-f fat.txt`)
- the default prefix is `https://fatlink.example` you can change it using `-b ` . `./build/fatlink -b "https://mysite.dev" -x 200 "https://example.com"`


i also added a gui but it is so bad to use that you will not wanna use it. 
to make the gui version run `make gui`


to use it, run `./build/fatlink-gui`