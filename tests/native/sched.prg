// The scheduler: the order processes run in each frame (priority, then
// creation; each line lists what ran since main's FRAME before, main being
// first), FRAME with percentages, the family locals (father, son, bigbro,
// smallbro), signals to one process, to a tree, to a type and to all, with
// FORCE and SIGNAL_ACTION, process states, LET_ME_ALONE, ONEXIT and EXIT
// with a code. Each frame prints a line with what ran in it.
import "mod_say";
import "mod_proc";

global
    int turn;           // frame number, counted by main
    string ran;         // what ran in this frame, in order
end

local
    string tag;
end

process runner(string name, int prio)
begin
    tag = name;
    priority = prio;
    loop
        ran += name + " ";
        frame;
    end
onexit
    say("  onexit " + name + " at turn " + turn);
end

process stepper(string name, int percent)
begin
    tag = name;
    priority = -10;
    loop
        ran += name + " ";
        frame(percent);
    end
end

// A family: a parent and its children, to signal trees.
process child(string name)
begin
    tag = name;
    priority = -20;
    loop
        ran += name + " ";
        frame;
    end
onexit
    say("  onexit " + name + " at turn " + turn);
end

process parent(string name)
begin
    tag = name;
    priority = -15;
    child(name + ".a");
    child(name + ".b");
    loop
        ran += name + " ";
        frame;
    end
onexit
    say("  onexit " + name + " at turn " + turn);
end

process stubborn()
begin
    tag = "stubborn";
    priority = -30;
    signal_action(s_kill, s_ign);
    loop
        ran += "stubborn ";
        frame;
    end
onexit
    say("  onexit stubborn at turn " + turn);
end

// After each FRAME of main, which runs first (highest priority): what ran
// since main's frame before. A function runs in an instance of its own, so
// main does the FRAME itself.
function report(string what)
begin
    turn++;
    say(turn + " " + what + ": " + ran);
    ran = "";
end

function string tags_of(int first)
private
    string list;
    int p;
begin
    p = first;
    while (p)
        list += p.tag + " ";
        p = p.bigbro;
    end
    return list;
end

function string states(int a, int b, int c)
begin
    return "" + get_status(a) + get_status(b) + get_status(c);
end

process main()
private
    int low, mid, high, half, double, tree1, tree2, stub, p, n;
begin
    priority = 100;
    tag = "main";

    // Priority, then creation order; the same priority keeps creation order.
    low = runner("low", 1);
    mid = runner("mid", 5);
    high = runner("high", 9);
    runner("mid2", 5);
    frame; report("created");
    frame; report("again");

    // Changing a priority moves the process in the next frame.
    low.priority = 50;
    frame; report("low raised");

    // Family locals: the newest son is main's son; brothers link them.
    say("son is mid2 " + (son.tag == "mid2") + " sons " + tags_of(son));
    say("father of high is main " + (high.father == id) + " smallbro of mid " + mid.smallbro.tag
        + " bigbro of mid " + mid.bigbro.tag);

    // FRAME with percentages: 200 runs every other frame, 50 twice a frame.
    half = stepper("slow", 200);
    double = stepper("fast", 50);
    frame; report("steppers");
    frame; report("steppers");
    frame; report("steppers");
    signal(half, s_kill);
    signal(double, s_kill);
    frame; report("steppers killed");

    // Sleep, freeze and wake one process.
    signal(mid, s_sleep);
    signal(high, s_freeze);
    say("states " + states(mid, high, low) + " running " + status_running + " sleeping " + status_sleeping
        + " frozen " + status_frozen);
    frame; report("mid asleep, high frozen");
    signal(mid, s_wakeup);
    signal(high, s_wakeup);
    frame; report("woken");

    // Trees: a signal with _TREE reaches the children.
    tree1 = parent("p1");
    tree2 = parent("p2");
    frame; report("trees");
    signal(tree1, s_sleep_tree);
    frame; report("p1 tree asleep");
    signal(tree1, s_wakeup_tree);
    signal(tree2, s_freeze);
    frame; report("p1 awake, p2 frozen alone");
    signal(tree2, s_wakeup);
    signal(tree1, s_kill_tree);
    frame; report("p1 tree killed");

    // A signal to a type reaches all its processes.
    signal(type child, s_sleep);
    frame; report("children asleep");
    signal(type child, s_wakeup);
    n = 0;
    while (p = get_id(type child))
        n++;
    end
    say("children " + n + " runners alive " + exists(type runner));
    frame; report("children awake");

    // SIGNAL_ACTION: a process can ignore S_KILL; S_KILL_FORCE still kills.
    stub = stubborn();
    frame; report("stubborn");
    signal(stub, s_kill);
    frame; report("stubborn ignores kill");
    signal(stub, s_kill_force);
    frame; report("forced");
    say("stubborn exists " + exists(stub));

    // LET_ME_ALONE kills everything but the caller.
    signal(tree2, s_kill_tree);
    frame; report("p2 tree killed");
    let_me_alone();
    frame; report("alone");
    say("runners " + exists(type runner) + " children " + exists(type child));

    // EXIT ends the program with a code (the ONEXIT of the others does not run).
    runner("last", 1);
    frame; report("last");
    exit("", 3);
    say("never printed");
end
