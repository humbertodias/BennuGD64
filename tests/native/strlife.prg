// The life of the runtime's strings (strings.c): every string variable holds
// the number of a slot with a usage count, and the slot is freed when the
// last variable lets it go. New strings take the next free slot, wrapping
// around the table, which grows only when none is free: the test makes
// thousands of strings and reads the slot numbers to see that the table did
// not grow (no string kept alive by mistake), through
// assignments, arrays and types, parameters, returned values, processes that
// end or are killed, and the conversions of numbers to text.
import "mod_say";
import "mod_proc";
import "mod_string";

type person
    string name;
    int age;
    string city;
end

global
    string shared;
    string names[3];
    person people[1];
    int done;
end

// The slot a string variable holds.
function int slot(string pointer p)
begin
    return *(int pointer)p;
end

function string greet(string who, int times)
private
    string r;
    int i;
begin
    for (i = 0; i < times; i++)
        r += "hi " + who + " ";
    end
    return trim(r);
end

process holder(string text)
private
    string mine;
begin
    mine = text + "!";
    shared = mine;          // shared now keeps it after the process ends
    done++;
    loop
        frame;
    end
end

process quick(string text, int n)
private
    string local_copy;
begin
    local_copy = text + n;
    done++;
end

process main()
private
    string a, b, c;
    string tmp;
    int i;
    dword d = 4000000000;
    word w = 65000;
    byte by = 250;
    float f = -2.5;
    int pid;
    int pointer ip;
begin
    a = "x" + 1;
    say("first slot below 4096 " + (slot(&a) < 4096));

    // Assignments share the slot; changing one makes a new one.
    b = a;
    c = b;
    say("shared " + (slot(&b) == slot(&a)) + (slot(&c) == slot(&a)));
    c += "y";
    say("changed " + (slot(&c) != slot(&a)) + " " + a + " " + c);

    // 100000 strings made and let go, several slots each.
    for (i = 0; i < 100000; i++)
        tmp = "n" + i;
    end
    say("tmp " + tmp + " bounded " + (slot(&tmp) < 4096));

    // Arrays and types keep their strings, and give them back.
    names[0] = "zero";
    names[1] = names[0] + "/one";
    names[2] = names[1];
    people[0].name = "Ana";
    people[0].city = "Recife";
    people[1].name = people[0].name + " Maria";
    people[1].city = people[0].city;
    people[0].age = len(people[1].name);
    say(names[0] + " " + names[1] + " " + names[2] + " " + (slot(&names[2]) == slot(&names[1])));
    say(people[1].name + " from " + people[1].city + " " + people[0].age);
    names[1] = "";
    names[2] = "";
    people[1].name = "";
    for (i = 0; i < 1000; i++)
        tmp = "again " + i;
    end
    say("after arrays bounded " + (slot(&tmp) < 4096));

    // Returned values and parameters.
    tmp = greet("Bob", 3);
    say("[" + tmp + "] " + len(tmp));
    for (i = 0; i < 1000; i++)
        tmp = greet("x" + i, 2);
    end
    say("after calls " + tmp + " bounded " + (slot(&tmp) < 4096));

    // Processes: their parameters and locals go away when they end or are
    // killed; what one gave to a global stays.
    for (i = 0; i < 50; i++)
        quick("q", i);
    end
    pid = holder("held");
    frame;
    say("done " + done + " shared " + shared);
    signal(pid, s_kill);
    frame;
    say("shared after kill " + shared + " alive " + exists(pid));
    shared = "";
    for (i = 0; i < 1000; i++)
        tmp = "end " + i;
    end
    say("after processes bounded " + (slot(&tmp) < 4096));

    // Numbers to text: unsigned types, floats, characters.
    say("dword " + d + " word " + w + " byte " + by + " float " + f + " " + (f * 3));
    say("chars " + a[0] + c[2] + " ucase " + ucase("mixed Case") + " pad [" + lpad("7", 3) + "]");
    ip = &d;
    tmp = "" + ip;
    say("pointer text " + len(tmp));

    // Comparisons between built strings.
    a = "ab" + "c";
    b = "a" + "bc";
    say("equal " + (a == b) + " less " + ("abc" < "abd") + " case " + strcasecmp("ABC", a));
end
