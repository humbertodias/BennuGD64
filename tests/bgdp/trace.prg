import "mod_say";
import "mod_string";

global
    int score = 3;
    float speed = 2.5;
    string name = "bgdp";
end

function int twice(int v)
begin
    return v * 2;
end

process worker(int n)
private
    byte b = 7;
    word w = 9;
begin
    say(name + " " + itoa(n + b + w));
end

begin
    worker(twice(score));
    if (speed > 2.0) say("fast"); end
    switch (score)
        case 1..2: say("low"); end
        case 3: say("three"); end
    end
end
