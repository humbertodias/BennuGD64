// A string switch must leave other strings alone. CASE on strings used to
// discard the value under the stack too, which at the top of a statement is
// the stack's header (its size, 8192 on 64-bit hosts): with that many
// strings, the one with that id lost a use and could be freed.
import "mod_say";

global
    string strs[9999];
    int matched;
end

process switcher(int round)
private
    string key;
begin
    key = "b" + round % 3;
    switch (key)
        case "b0":          matched += 1; end
        case "b1", "b2":    matched += 10; end
        case "c0".."c9":    matched += 100; end
    end
end

process main()
private
    int i, bad;
begin
    for (i = 0; i < 10000; i++)
        strs[i] = "s" + i;
    end
    for (i = 0; i < 5; i++)
        switcher(i);
    end
    for (i = 0; i < 10000; i++)
        if (strs[i] != "s" + i)
            bad++;
        end
    end
    say("matched " + matched + " damaged strings " + bad);
end
