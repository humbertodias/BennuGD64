// mod_regex (bgdcore): REGEX and its REGEX_REG registers, letter case,
// REGEX_REPLACE with back references and empty matches, SPLIT into a short
// array, JOIN, and patterns that do not compile.
import "mod_say";
import "mod_regex";

global
    string parts[5];
    string names[3] = "one", "", "three", "four";
end

process main()
private
    int i, n;
    string s;
begin
    say("regex " + regex("b+", "aabbbcc") + " [" + regex_reg[0] + "]");
    say("regex groups " + regex("([a-z]+)-([0-9]+)", "id: Item-42 end") + " [" + regex_reg[0] + "] ["
        + regex_reg[1] + "] [" + regex_reg[2] + "]");
    say("regex case " + regex("HELLO", "say hello") + " " + regex("^x", "yx") + " " + regex("$", "abc"));
    say("regex none " + regex("z+", "abc") + " [" + regex_reg[0] + "]");
    say("regex bad " + regex("(", "abc") + " " + regex("a{2,1}", "aaa"));
    say("regex empty " + regex("", "abc") + " " + regex("a*", "") + " [" + regex_reg[0] + "]");

    say("replace [" + regex_replace("o", "0", "foo boo") + "]");
    say("replace refs [" + regex_replace("([a-z]+)=([0-9]+)", "\2:\1", "a=1, bb=22, c") + "] [" + regex_reg[1] + "]");
    say("replace case [" + regex_replace("A", "x", "aAa") + "]");
    say("replace empty [" + regex_replace("x*", "-", "abc") + "]");
    say("replace none [" + regex_replace("q", "z", "abc") + "] [" + regex_replace("q", "z", "") + "]");
    say("replace bad [" + regex_replace("[", "z", "a[b") + "]");
    say("replace grow [" + regex_replace("a", "\0\0\0", "banana") + "]");

    n = split("[,;] *", "a, b;c,,d", &parts[0], 6);
    s = "split " + n; for (i = 0; i < n; i++) s += " [" + parts[i] + "]"; end say(s);
    n = split(",", "1,2,3,4,5,6,7,8", &parts[0], 3);
    s = "split short " + n; for (i = 0; i < n; i++) s += " [" + parts[i] + "]"; end say(s);
    n = split("x", "abc", &parts[0], 6);
    say("split none " + n + " [" + parts[0] + "]");
    n = split("(", "abc", &parts[0], 6);
    say("split bad " + n);

    say("join [" + join(", ", &names[0], 4) + "] [" + join("", &names[0], 2) + "] [" + join("-", &names[0], 1)
        + "] [" + join("-", &names[0], 0) + "]");
end
