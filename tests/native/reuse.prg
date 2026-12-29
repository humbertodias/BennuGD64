// The runtime keeps the instances it destroys and gives their memory to the
// next instances of the same process (instance.c): each one must start as a
// new one, and a child must not take a new instance in its dead caller's
// memory for its caller.
import "mod_say";
import "mod_proc";

global
    int log_sum;
end

process counted(int n)
private
    int mine = 3;
    string label = "init";
begin
    // Every instance starts with the declared values, whatever the one
    // before it in this memory left.
    log_sum += mine * 1000 + n;
    say("counted " + n + " mine " + mine + " label " + label);
    mine = 99;
    label = "used " + n;
end

function int slow(int frames, int value)
begin
    while (frames > 0)
        frames--;
        frame;
    end
    return value;
end

process caller(int which)
private
    int r;
begin
    frame;                          // main gets the id and goes on
    r = slow(which, which * 11);    // waits for slow here
    say("caller " + which + " got " + r);
onexit
    say("caller " + which + " onexit r " + r);
end

process twin(int base)
private
    int copy;
begin
    clone
        copy = 1;
    end
    say("twin " + base + " copy " + copy);
end

process main()
private
    int i, first;
begin
    for (i = 0; i < 12; i++)
        counted(i);
    end
    say("log " + log_sum);

    // The first caller waits 4 frames in slow; killed after 2, its memory goes
    // to the second, which waits 6 frames. When the first one's slow
    // returns, the second must go on waiting for its own.
    first = caller(4);
    frame;
    signal(first, s_kill);
    frame;
    caller(6);
    for (i = 0; i < 10; i++)
        frame;
    end

    for (i = 0; i < 3; i++)
        twin(i);
    end
    frame;
    say("done");
end
