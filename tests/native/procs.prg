// Processes: FRAME scheduling, priority, father/son, remote locals, signals, CALL waits, ONEXIT.
import "mod_say";
import "mod_proc";

global
    int ticks;
end

local
    int value;
end

process worker(int id, int steps)
private
    int i;
begin
    value = id * 100;
    for (i = 0; i < steps; i++)
        say("worker " + id + " step " + i + " tick " + ticks);
        frame;
    end
    say("worker " + id + " done");
onexit
    say("worker " + id + " onexit");
end

process sleeper()
begin
    loop
        say("sleeper awake tick " + ticks);
        frame;
    end
end

function int waits(int n)
begin
    while (n > 0)
        say("function frame " + n);
        n--;
        frame;
    end
    return 77;
end

process main()
private
    int w1, w2, s, r;
begin
    priority = 10;
    w1 = worker(1, 3);
    w2 = worker(2, 2);
    s = sleeper();
    say("father of w1 is main " + (father == 0) + " son " + (son == w2 || son == s));
    say("remote value " + w1.value + " " + w2.value);
    frame;
    ticks++;
    signal(s, s_sleep);
    frame;
    ticks++;
    signal(s, s_wakeup);
    frame;
    ticks++;
    r = waits(2);
    say("waits returned " + r);
    signal(s, s_kill);
    frame;
    say("exists " + exists(w1) + exists(w2) + exists(s));
end
