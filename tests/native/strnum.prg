// mod_string (bgdcore): the functions that give a number. Empty strings,
// signs, leading spaces, bytes above 127 and find from the end.
import "mod_say";
import "mod_string";

global
    string empty = "";
    string text = "BennuGD native";
end

process main()
private
    string s;
    int i;
begin
    say("len " + len(text) + " " + strlen(empty) + " " + len("a"));
    say("atoi " + atoi("123") + " " + atoi("-45x") + " " + atoi("  7") + " " + atoi("") + " " + atoi("abc"));
    say("atof " + atof("3.5") + " " + atof("-0.25") + " " + atof("1e3") + " " + atof(""));
    s = chr(200);
    say("asc " + asc("A") + " " + asc(empty) + " " + asc(s) + " " + asc("zz"));
    say("find " + find(text, "nn") + " " + find(text, "native") + " " + find(text, "x") + " " + find(text, ""));
    for (i = -16; i <= 16; i += 4)
        say("find from " + i + " " + find(text, "n", i) + " " + find(text, "GD", i));
    end
    say("find empty " + find(empty, "a") + " " + find(empty, ""));
end
