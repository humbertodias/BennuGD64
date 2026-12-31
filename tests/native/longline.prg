// Lines longer than the readers' buffers, in a file embedded in the DCB
// (bgdc -f longline.txt): fgets reads them in pieces and joins them
// (core/bgdcore/src/files.c, the XFILE branch of file_gets). Lines that
// start with FAIL fail the test (compare.cmake).
import "mod_say";
import "mod_file";
import "mod_string";

function check(string what, int got, int expected)
begin
    if (got == expected)
        say(what + " = " + got);
    else
        say("FAIL " + what + " = " + got + ", expected " + expected);
    end
end

process main()
private
    int f, i, ok;
    string line;
end
begin
    f = fopen("longline.txt", O_READ);
    // 3000 letters, a to z over and over
    line = fgets(f);
    check("long length", len(line), 3000);
    ok = 1;
    for (i = 0; i < 3000; i++)
        if (asc(substr(line, i, 1)) != 97 + i % 26) ok = 0; break; end
    end
    check("long letters", ok, 1);
    line = fgets(f);
    say("short: [" + line + "]");
    // 1023 characters: the size of one piece
    line = fgets(f);
    check("piece length", len(line), 1023);
    line = fgets(f);
    say("last: [" + line + "]");
    check("eof", feof(f), 1);
    fclose(f);
end
