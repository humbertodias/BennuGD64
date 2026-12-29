// mod_string (bgdcore): the functions that give a string, and STRCASECMP.
// Empty strings, negative positions, bytes above 127, padding shorter than the
// text, numbers at the limits. Its output must not change when they move.
import "mod_say";
import "mod_string";

global
    string empty = "";
    string text = "  BennuGD Native \t";
    string hi;
end

process main()
private
    int i;
    string s;
begin
    hi = chr(225) + chr(241) + "z";
    say("ucase [" + ucase(text) + "] [" + ucase(empty) + "] " + asc(ucase(hi)) + " " + asc(substr(ucase(hi), 1, 1)));
    say("lcase [" + lcase(text) + "] " + asc(lcase(chr(193))) + " " + asc(lcase(chr(209))));
    say("strcasecmp " + strcasecmp("abc", "ABC") + " " + strcasecmp("abc", "abd") + " " + strcasecmp("b", "A")
        + " " + strcasecmp("", "a") + " " + strcasecmp(hi, ucase(hi)));
    for (i = -20; i <= 20; i += 5)
        say("substr " + i + " [" + substr(text, i, 4) + "] [" + substr(text, i) + "] [" + substr(text, 2, i) + "]");
    end
    say("substr empty [" + substr(empty, 0, 3) + "] [" + substr(empty, -1) + "]");
    say("pad [" + lpad("ab", 5) + "] [" + rpad("ab", 5) + "] [" + lpad("abcdef", 3) + "] [" + rpad(empty, 2) + "]");
    say("itoa " + itoa(0) + " " + itoa(-1) + " " + itoa(2147483647) + " " + itoa(-2147483648));
    say("ftoa " + ftoa(0.0) + " " + ftoa(1.5) + " " + ftoa(-0.125) + " " + ftoa(100.0) + " " + ftoa(1.0 / 3.0));
    say("chr [" + chr(65) + "] " + len(chr(0)) + " " + asc(chr(255)) + " " + asc(chr(256 + 66)));
    say("trim [" + trim(text) + "] [" + trim("   ") + "] [" + trim(empty) + "] [" + trim("x") + "]");
    say("strrev [" + strrev("abc") + "] [" + strrev(empty) + "] [" + strrev("a") + "]");
    say("format " + format(0) + " " + format(1234567) + " " + format(-1234567) + " " + format(999));
    say("format f " + format(1234.5) + " " + format(-0.5) + " " + format(1234567.25, 2) + " " + format(3.14159, 0) + " " + format(-9876.5, 1));
    // INT2STR and FLOAT2STR in the interpreter use the same conversions.
    s = "conv " + 42 + " " + (-7) + " " + 2.5;
    say(s);
end
