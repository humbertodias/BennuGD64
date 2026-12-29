// Loops, switch, labels, GOTO-free control flow and function calls with return values.
import "mod_say";

global
    int data[9] = 5, 3, 8, 1, 9, 2, 7, 4, 6, 0;
end

function int fact(int n)
begin
    if (n <= 1) return 1; end
    return n * fact(n - 1);
end

function int sum_to(int n)
private
    int i, s;
begin
    for (i = 1; i <= n; i++)
        s += i;
    end
    return s;
end

process main()
private
    int i, j, k, tmp;
begin
    say("fact " + fact(10) + " sum " + sum_to(100));
    i = 0;
    while (i < 5)
        i++;
        if (i == 2) continue; end
        say("while " + i);
    end
    i = 0;
    repeat
        i += 3;
    until (i > 10)
    say("repeat " + i);
    i = 0;
    loop
        i++;
        if (i >= 4) break; end
    end
    say("loop " + i);
    from i = 10 to 1 step -3;
        say("from " + i);
    end
    for (i = 0; i < 9; i++)
        for (j = 0; j < 9 - i; j++)
            if (data[j] > data[j + 1])
                tmp = data[j]; data[j] = data[j + 1]; data[j + 1] = tmp;
            end
        end
    end
    for (i = 0; i < 10; i++) k = k * 10 + data[i]; end
    say("sorted " + k);
    for (i = 0; i < 6; i++)
        switch (i)
            case 0: say("zero"); end
            case 1, 2: say("one or two"); end
            case 3..4: say("three to four"); end
            default: say("other " + i); end
        end
    end
end
