// What the runtime reads from the types of a program (its varspaces):
// copying structs that hold strings, nested structs and arrays of them (each
// copy keeps its own strings), and SAVE, LOAD, FWRITE and FREAD of those
// types. Writes one file, which it removes.
import "mod_say";
import "mod_file";

type item
    string name;
    int count;
end

type bag
    string owner;
    item items[2];
    struct pos
        int px, py;
        string where;
    end
    float weight;
    byte tags[1];
end

global
    bag one, two, back;
    bag shelf[1];
    bag shelf_back[1];
    string names[2] = "ann", "bob", "cid";
    string names_back[2];
end

// The whole bag in one line.
function string show(bag pointer b)
private
    int i;
    string s;
end
begin
    s = b.owner + " [";
    for (i = 0; i < 3; i++) s += b.items[i].name + ":" + b.items[i].count + " "; end
    s += "] " + b.pos.px + "," + b.pos.py + " " + b.pos.where + " " + b.weight + " " + b.tags[0] + b.tags[1];
    return s;
end

process main()
private
    int f, i;
    string tmp;
end
begin
    one.owner = "zoe";
    for (i = 0; i < 3; i++)
        one.items[i].name = "item" + i;
        one.items[i].count = i * 10 + 1;
    end
    one.pos.px = 3; one.pos.py = -4; one.pos.where = "attic";
    one.weight = 1.25;
    one.tags[0] = 7; one.tags[1] = 255;
    say("one: " + show(&one));

    // A copy has its own strings: changing either leaves the other.
    two = one;
    say("two: " + show(&two));
    one.owner = "yan";
    one.items[1].name = "changed";
    one.pos.where = "cellar";
    say("after changing one, two: " + show(&two));
    tmp = "temp" + 1;
    two.items[0].name = tmp;
    tmp = "other";
    say("two after its own change: " + show(&two) + " | one: " + show(&one));

    // Arrays of structs and of strings.
    shelf[0] = two;
    shelf[1] = one;
    say("shelf: " + show(&shelf[0]) + " | " + show(&shelf[1]));
    names_back = names;
    names[0] = "xavier";
    say("names copy: " + names_back[0] + " " + names_back[1] + " " + names_back[2] + " | " + names[0]);

    // SAVE and LOAD of a nested struct, and of an array of them.
    say("save " + save("model.dat", one) + " load " + load("model.dat", back));
    say("back: " + show(&back));
    say("save " + save("model.dat", shelf) + " load " + load("model.dat", shelf_back));
    say("shelf back: " + show(&shelf_back[0]) + " | " + show(&shelf_back[1]));
    say("save " + save("model.dat", names) + " load " + load("model.dat", names_back));
    say("names back: " + names_back[0] + " " + names_back[1] + " " + names_back[2]);

    // FWRITE and FREAD of two values in one file.
    f = fopen("model.dat", O_WRITE);
    say("fwrite " + fwrite(f, two) + " " + fwrite(f, names));
    fclose(f);
    back.owner = ""; back.items[2].name = ""; back.pos.where = "";
    names_back[1] = "";
    f = fopen("model.dat", O_READ);
    say("fread " + fread(f, back) + " " + fread(f, names_back));
    fclose(f);
    say("fread back: " + show(&back) + " | " + names_back[0] + " " + names_back[1] + " " + names_back[2]);

    fremove("model.dat");
    say("left " + fexists("model.dat"));
end
