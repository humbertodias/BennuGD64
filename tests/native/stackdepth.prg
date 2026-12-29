// Mode L of the native backend (doc/native.md), where stack values live in C
// locals: calls that wait in a FRAME with values under them, return values
// the child writes to the caller's stack, ONEXIT entered in the middle of an
// expression, CLONE, switch and nested calls.
import "mod_say";
import "mod_proc";

global
    int ticks;
end

function int slow(int n)
begin
    frame;                      // the caller waits, with values on its stack
    frame;
    return n * 2;
end

function int add3(int a, int b, int c)
begin
    return a + b * 10 + c * 100;
end

process child(int n)
begin
    frame;                      // gives its id back to the caller here
    say("child " + n + " tick " + ticks);
end

process waiter()
private
    int r;
begin
    r = 1000 + slow(4) * (3 + slow(5));
    say("waiter " + r);
end

process dies_inside()
private
    int x;
begin
    x = 7;
    x = 1 + signal(id, s_kill);
    say("dies_inside not reached " + x);
onexit
    say("dies_inside onexit x " + x);
end

process killed_waiting()
private
    int r;
begin
    frame;                                  // main gets the id and goes on
    r = 5 + slow(9) + slow(9) * slow(9);    // main kills it in one of these waits
    say("killed_waiting not reached " + r);
onexit
    say("killed_waiting onexit r " + r);
end

process twin(int base)
private
    int copy, v;
begin
    v = base;
    clone
        copy = 1;
        v = v + 50;
    end
    say("twin copy " + copy + " v " + v + " sum " + (v + copy * 3 + add3(1, 2, 3)));
end

function string kind(int n)
begin
    switch (n)
        case 0:     return "zero"; end
        case 1, 2:  return "small"; end
        case 3..9:  return "digit"; end
        default:    return "big"; end
    end
end

process main()
private
    int a, b, k, kw;
    string s;
begin
    a = add3(1, add3(2, 3, 4), add3(5, 6, 7));
    say("nested " + a);
    b = 3 * (2 + (child(1) > 0)) + 4 * (1 + exists(id));
    say("child in expression " + b);
    waiter();
    dies_inside();
    kw = killed_waiting();
    twin(10);
    for (k = 0; k < 12; k += 3)
        s = s + kind(k) + " ";
    end
    s = s + kind(2) + " " + kind(40);
    say("kinds " + s);
    frame;
    ticks++;
    signal(kw, s_kill);
    frame;
    ticks++;
    frame;
    ticks++;
    frame;
    ticks++;
    say("main " + (10 + slow(1) + slow(2) * 3) + " tick " + ticks);
end
