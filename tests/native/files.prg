// Files and folders on disk (mod_file, mod_dir): written, read, moved and
// removed in a folder of its own, which it leaves as it found it. Covers the
// file layer (files.c, dirs.c) before it moves into bgdcore.
import "mod_say";
import "mod_file";
import "mod_dir";
import "mod_string";

type record
    int id;
    string label;
    float weight;
    byte flags[3];
end

global
    record saved, loaded;
    int numbers[4] = 1, 22, 333, 4444;
    int back[4];
end

process main()
private
    int f, n, i, found, dirs, entries;
    string line, name, here, all;
    byte b;
begin
    here = cd();
    if (fexists("files-test")) say("leftover files-test"); end
    say("mkdir " + mkdir("files-test") + " exists " + fexists("files-test"));
    say("chdir " + chdir("files-test") + " moved " + (cd() != here));

    // Text: fputs adds the line end, fgets drops it; FILE reads it whole.
    f = fopen("lines.txt", O_WRITE);
    say("open for writing " + (f != 0));
    fputs(f, "first line");
    fputs(f, "second line\n");
    fputs(f, "");
    fputs(f, "fourth");
    fclose(f);
    say("whole length " + len(file("lines.txt")));
    f = fopen("lines.txt", O_READ);
    say("length " + flength(f));
    n = 0;
    while (!feof(f))
        line = fgets(f);
        say(n + ": [" + line + "]");
        n++;
    end
    fclose(f);

    // Binary: FWRITE/FREAD of variables and of memory, seek, tell, rewind.
    f = fopen("data.bin", O_WRITE);
    say("fwrite array " + fwrite(f, numbers));
    b = 200;
    say("fwrite byte " + fwrite(f, b));
    say("fwrite memory " + fwrite(&numbers[1], 8, f));
    say("tell after writes " + ftell(f));
    fclose(f);
    f = fopen("data.bin", O_READWRITE);
    say("length " + flength(f));
    say("fread array " + fread(f, back) + " -> " + back[0] + " " + back[1] + " " + back[2] + " " + back[3]);
    fread(f, b);
    say("byte " + b + " tell " + ftell(f));
    back[0] = 0;
    back[1] = 0;
    say("fread memory " + fread(&back[0], 8, f) + " -> " + back[0] + " " + back[1]);
    say("eof " + feof(f));
    fseek(f, 4, SEEK_SET);
    fread(f, n);
    say("seek 4 -> " + n);
    fseek(f, -4, SEEK_END);
    fread(f, n);
    say("seek -4 from end -> " + n);
    frewind(f);
    say("rewound tell " + ftell(f));
    fseek(f, 0, SEEK_SET);
    n = 55555;
    fwrite(f, n);
    fflush(f);
    fseek(f, 0, SEEK_SET);
    fread(f, n);
    say("overwritten first " + n);
    fclose(f);

    // SAVE and LOAD of a struct with a string, a float and an array.
    saved.id = 7;
    saved.label = "seven";
    saved.weight = 2.5;
    saved.flags[0] = 1;
    saved.flags[2] = 9;
    say("save " + save("record.dat", saved));
    say("load " + load("record.dat", loaded));
    say("loaded " + loaded.id + " " + loaded.label + " " + loaded.weight + " " + loaded.flags[0] + loaded.flags[1] + loaded.flags[2]);

    // Compressed files.
    f = fopen("packed.gz", O_ZWRITE);
    fputs(f, "packed text");
    fclose(f);
    f = fopen("packed.gz", O_ZREAD);
    say("zread [" + fgets(f) + "]");
    fclose(f);

    // Moving, listing, removing.
    say("fmove " + fmove("lines.txt", "moved.txt") + " old " + fexists("lines.txt") + " new " + fexists("moved.txt"));
    say("mkdir sub " + mkdir("sub"));
    found = 0;
    dirs = 0;
    entries = 0;
    loop
        name = glob("*");
        if (name == "") break; end
        entries++;
        if (fileinfo.directory) dirs++; end
        if (name == "moved.txt") found = fileinfo.size; end
    end
    say("glob entries " + entries + " folders " + dirs + " moved.txt size " + found);
    f = diropen("*.bin");
    all = "";
    loop
        name = dirread(f);
        if (name == "") break; end
        all += name + ";";
    end
    dirclose(f);
    say("dirread *.bin [" + all + "]");
    say("missing " + fopen("nothere.txt", O_READ) + " exists " + fexists("nothere.txt"));

    say("rmdir sub " + rmdir("sub"));
    say("fremove " + fremove("moved.txt") + " rm " + rm("data.bin"));
    fremove("record.dat");
    fremove("packed.gz");
    say("chdir back " + chdir(here) + " same " + (cd() == here));
    say("rmdir " + rmdir("files-test") + " exists " + fexists("files-test"));
end
