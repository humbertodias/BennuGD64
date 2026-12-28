// String operations: concatenation, comparison, conversion, indexing, char arrays.
import "mod_say";
import "mod_string";

global
    string s = "Hello";
    string t = "World";
    char c = "A";
    char buf[15] = "fixed";
end

process main()
private
    string u;
    int n;
begin
    u = s + ", " + t + "!";
    say(u);
    say("len " + len(u) + " upper " + ucase(u) + " lower " + lcase(u));
    say("cmp " + (s == "Hello") + (s != t) + (s < t) + (s > t) + (s <= "Hello") + (t >= s));
    say("sub " + substr(u, 7, 5) + " find " + find(u, "World"));
    say("char " + c + " " + u[1] + " " + asc("B") + " " + chr(67));
    n = atoi("42") + 1;
    say("atoi " + n + " atof " + atof("1.25") + " itoa " + itoa(99));
    say("buf " + buf);
    buf = "changed";
    say("buf " + buf);
    u += " more";
    say(u);
    switch (t)
        case "Hello": say("case hello"); end
        case "World": say("case world"); end
        default: say("case default"); end
    end
    switch (s)
        case "A".."M": say("range a-m"); end
        default: say("range other"); end
    end
end
