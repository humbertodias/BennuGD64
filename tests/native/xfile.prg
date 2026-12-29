// Files embedded in the DCB (bgdc -f xfile.txt): whole, by line, seek and read.
// The native game reads them from the DCB in its memory.
import "mod_say";
import "mod_file";
import "mod_string";

process main()
private
    int f;
    int n;
    string line;
    byte b;
begin
    say("file: [" + file("xfile.txt") + "]");
    f = fopen("xfile.txt", O_READ);
    say("open " + (f != 0) + " length " + flength(f));
    n = 0;
    while (!feof(f))
        line = fgets(f);
        say(n + ": [" + line + "]");
        n++;
    end
    fseek(f, 6, SEEK_SET);
    fread(f, b);
    say("byte at 6: " + b + " tell " + ftell(f));
    fclose(f);
    say("missing " + fopen("nothere.txt", O_READ));
end
