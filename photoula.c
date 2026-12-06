#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>

static int n;        // input magic number digit (1-6)
static bool bin_out; // true if output encoding is binary

static void error(int type){ // Prints the error message and exits
    const char *msg[] = {"", "Usage: ./photoula --to <ppm|pgm|pbm> [options]",
                         "Input error!", "Unsupported conversion"};
    fprintf(stderr, "%s", msg[type]);
    exit(1);
}
static bool isws(int ch){ return ch == ' ' || ch == '\n' || ch == '\t' || ch == '\r'; }

static int getcharEOF(void){ // getchar() that errors on EOF
    int ch = getchar();
    if(ch == EOF) error(2);
    return ch;
}
static int readnum(void){ // Reads one non-negative integer, skipping leading whitespace
    int ch, result = 0;
    while(isws(ch = getcharEOF())){}
    if(ch < '0' || ch > '9') error(2);
    do{
        result = result * 10 + (ch - '0'); // append digit on the right
        ch = getchar();
        if(ch != EOF && !isws(ch) && (ch < '0' || ch > '9')) error(2);
    }while(ch != EOF && !isws(ch));
    return result;
}
static int rd(void){ return n <= 3 ? readnum() : getcharEOF(); } // ascii or binary sample

static int num(const char *s, int lo, int hi){ // strtol with full validation
    char *end;
    long v = strtol(s, &end, 10);
    if(*end != '\0' || v < lo || v > hi) error(1);
    return (int)v;
}
static void emit(int v){ // Writes one sample in the chosen encoding
    if(bin_out) putchar(v); else printf("%i ", v);
}

int main(int argc, char *argv[]){
    const char *to = NULL, *enc = NULL, *opt, *val;
    static const char rgb[] = "rgb";
    int w[3] = {-1, -1, -1}, threshold = -1, i, j, k, ch;
    if(argc == 1) error(1);
    for(i = 1; i < argc; i++){
        if(!strcmp(argv[i], "--help")){
            printf("Usage: ./photoula --to ppm/pgm/pbm --[additional arguments]"
                   "\nAdditional arguments can include:\n"
                   "--threshold T => Sets gray thresholds for pbm\n"
                   "--encoding ascii/binary => Text or binary format for the result file\n"
                   "--r/g/b R/G/B => Determines brightness values.");
            return 0;
        }
    }
    for(i = 1; i < argc; i += 2){ // every option takes exactly one value
        opt = argv[i];
        val = argv[i + 1]; // argv[argc] is NULL
        if(!val) error(1);
        if(!strcmp(opt, "--to") && !to) to = val;
        else if(!strcmp(opt, "--encoding") && !enc) enc = val;
        else if(!strcmp(opt, "--threshold") && threshold < 0) threshold = num(val, 0, 1000);
        else if(strlen(opt) == 3 && !strncmp(opt, "--", 2) && strchr(rgb, opt[2])
                && w[strchr(rgb, opt[2]) - rgb] < 0) w[strchr(rgb, opt[2]) - rgb] = num(val, 0, 1000);
        else error(1);
    }
    int tk = !to ? -1 : !strcmp(to, "pbm") ? 0 : !strcmp(to, "pgm") ? 1 : !strcmp(to, "ppm") ? 2 : -1;
    if(tk < 0) error(1);
    if(enc && strcmp(enc, "ascii") && strcmp(enc, "binary")) error(1);
    if(threshold >= 0 && tk != 0) error(1); // --threshold only makes sense for pbm

    int wc = (w[0] >= 0) + (w[1] >= 0) + (w[2] >= 0); // how many weights were given
    bool weighted = wc > 0, badweights = weighted && (wc < 3 || w[0] + w[1] + w[2] == 0);
    if(!weighted){ w[0] = 299; w[1] = 587; w[2] = 114; }

    char type[3] = {0};
    type[0] = (char)getchar();
    type[1] = (char)getchar(); // magic number
    if(type[0] != 'P' || type[1] < '1' || type[1] > '6') error(2);
    n = type[1] - '0';
    int ik = (n - 1) % 3; // input kind: 0 = pbm, 1 = pgm, 2 = ppm
    if(weighted && ik != 2) error(3);
    if(badweights) error(1);
    bin_out = enc ? !strcmp(enc, "binary") : n >= 4; // default follows the input encoding

    while(true){ // skip whitespace and comments before the header
        while(isws(ch = getcharEOF())){}
        if(ch != '#') break;
        while((ch = getcharEOF()) != '\n'){}
    }
    ungetc(ch, stdin);
    int width = readnum(), height = readnum(), max = 255;
    if(ik != 0){
        max = readnum();
        if(max <= 0 || max > 255) error(2);
    }
    if((tk == 2 && ik != 2) || (tk == 1 && ik == 0)) error(3); // pgm/pbm -> ppm, pbm -> pgm
    if(tk == 0 && ik != 0){
        if(threshold < 0) threshold = (max + 1) / 2; // default threshold
        if(threshold > max) error(2);
    }

    printf("P%d\n%d %d\n", tk + 1 + (bin_out ? 3 : 0), width, height);
    if(tk) printf("%d\n", max);

    int c[3], v, cur = 0, bits = 0, count = 0; // cur = current input byte, bits/count = output byte being built
    for(i = 0; i < height; i++){
        for(j = 0; j < width; j++){
            if(ik == 2){ // colour pixel
                for(k = 0; k < 3; k++) c[k] = rd();
                if(tk == 2){
                    for(k = 0; k < 3; k++){
                        if(c[k] > max) error(2);
                        emit(c[k]);
                    }
                    continue;
                }
                v = (w[0] * c[0] + w[1] * c[1] + w[2] * c[2]) / (w[0] + w[1] + w[2]);
            }else if(ik == 1){ // grey pixel
                v = rd();
            }else if(n == 1){ // P1: one character per pixel
                while(isws(ch = getcharEOF())){}
                if(ch != '0' && ch != '1') error(2);
                v = ch - '0';
            }else{ // P4: 8 pixels per byte
                if(j % 8 == 0){
                    cur = getcharEOF();
                    if(bin_out) putchar(cur); // P4 -> P4 is copied byte for byte
                }
                if(bin_out) continue;
                v = (cur >> (7 - j % 8)) & 1;
            }
            if(ik && v > max) error(2);
            if(tk == 0){
                if(ik) v = (v > threshold) ? 0 : 1; // grey/colour -> black or white
                if(!bin_out) printf("%i ", v);
                else{
                    bits = (bits << 1) | v;
                    if(++count == 8){ putchar(bits); bits = count = 0; }
                }
            }else{
                emit(v);
            }
        }
        if(!bin_out) putchar('\n');
        else if(count > 0){ // pad the last byte of the row with 1s
            putchar((bits << (8 - count)) | ((1 << (8 - count)) - 1));
            bits = count = 0;
        }
    }
    if(n >= 4 && getchar() != EOF) error(2); // binary files must end here
    while((ch = getchar()) != EOF){
        if(!isws(ch)) error(2); // only whitespace may remain
    }
    return 0;
}
