// mod_rand (bgdcore): a seeded sequence, ranges in either order, a range wider
// than RAND_MAX and a single value. Same libc, same sequence, in bgdi and native.
import "mod_say";
import "mod_rand";

process main()
private
    int i;
    string s;
begin
    say("seed " + rand_seed(42));
    for (i = 0; i < 8; i++)
        s = s + rand(1, 100) + " ";
    end
    say("1..100 " + s);
    s = "";
    for (i = 0; i < 8; i++)
        s = s + rand(10, -10) + " ";
    end
    say("10..-10 " + s);
    say("wide " + rand(-2000000000, 2000000000) + " " + rand(-2147483648, 2147483647));
    say("one " + rand(7, 7));
    rand_seed(42);
    say("again " + rand(1, 100));
end
