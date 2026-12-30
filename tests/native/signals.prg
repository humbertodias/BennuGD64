// mod_proc and mod_timers: what each signal does to a state (0 dead,
// 1 killed, 2 running, 3 sleeping, 4 frozen), what SIGNAL_ACTION ignores,
// set on one process, a type or all, for each signal and its tree, what
// FORCE overrides, the values SIGNAL returns, EXISTS, GET_ID by type and for
// all (and how a FRAME restarts it), GET_STATUS, LET_ME_ALONE and EXIT with
// a message; and the timers.
import "mod_say";
import "mod_proc";
import "mod_timers";

local
    string tag;
end

process idle(string name)
begin
    tag = name;
    loop
        frame;
    end
end

process family(string name)
begin
    tag = name;
    idle(name + ".a");
    idle(name + ".b");
    loop
        frame;
    end
end

// The states of three processes.
function string st(int a, int b, int c)
begin
    return "" + get_status(a) + get_status(b) + get_status(c);
end

// The tags and states of what GET_ID gives for a type (0: all), in order.
function string scan(int t)
private
    int p;
    string s;
end
begin
    while ((p = get_id(t)))
        s += p.tag + get_status(p) + " ";
    end
    return s;
end

// One signal on a fresh process that ignores it, then with FORCE, then
// obeying it again. Starts from the state given (sleeping for wakeup).
function test_one(string what, int sig, int force, int start)
private
    int p, r;
    string s;
end
begin
    p = idle(what);
    if (start != 0) signal(p, start); end
    signal_action(p, sig, s_ign);
    r = signal(p, sig);
    s = what + ": ignored " + get_status(p);
    signal(p, force);
    s += " forced " + get_status(p);
    signal_action(p, sig, s_dfl);
    if (start != 0) signal(p, start + s_force); end
    signal(p, sig);
    s += " obeyed " + get_status(p) + " returns " + r;
    say(s);
    signal(p, s_kill_force);
end

process main()
private
    int a, b, c, f, g, n, r1, r2, t1, t2;
end
begin
    priority = 100;

    // Each signal, ignored, forced and obeyed.
    test_one("kill", s_kill, s_kill_force, 0);
    test_one("sleep", s_sleep, s_sleep_force, 0);
    test_one("freeze", s_freeze, s_freeze_force, 0);
    test_one("wakeup", s_wakeup, s_wakeup_force, s_sleep);
    frame;

    // The trees: the father ignores, its children do not.
    f = family("f");
    g = family("g");
    frame;
    signal_action(f, s_sleep_tree, s_ign);
    signal(f, s_sleep_tree);
    say("sleep tree, father ignores: " + scan(type idle) + "| f " + get_status(f));
    signal(f, s_freeze_tree_force);
    say("freeze tree forced: f " + get_status(f));
    signal_action(f, s_wakeup_tree, s_ign);
    signal(f, s_wakeup_tree);
    say("wakeup tree, father ignores: f " + get_status(f) + " | " + scan(type idle));
    signal(f, s_wakeup_tree_force);
    say("wakeup tree forced: f " + get_status(f) + " | " + scan(type idle));
    signal_action(g, s_kill_tree, s_ign);
    signal(g, s_kill_tree);
    say("kill tree, father ignores: g " + get_status(g) + " | " + scan(type idle));
    // The plain signal is a mask of its own.
    signal(g, s_kill);
    say("kill after tree ignored: g " + get_status(g));
    frame;

    // SIGNAL_ACTION on a type and on all; ALL_PROCESS spares the caller.
    a = idle("a");
    b = idle("b");
    c = idle("c");
    signal_action(type idle, s_sleep, s_ign);
    signal(type idle, s_sleep);
    say("type ignores sleep: " + st(a, b, c));
    signal_action(b, s_sleep, s_dfl);
    signal(type idle, s_sleep);
    say("b obeys again: " + st(a, b, c));
    signal_action(all_process, s_freeze, s_ign);
    signal(all_process, s_freeze);
    say("all ignore freeze: " + st(a, b, c) + " f " + get_status(f));
    signal_action(all_process, s_freeze, s_dfl);
    r1 = signal(all_process, s_freeze_tree);
    say("all freeze, tree dropped: " + st(a, b, c) + " f " + get_status(f) + " main " + get_status(id));
    signal(all_process, s_wakeup_force);
    say("all woken: " + st(a, b, c) + " f " + get_status(f));

    // What SIGNAL returns, and an unknown signal.
    r2 = signal(type idle, s_wakeup);
    say("returns: all " + r1 + " type " + r2 + " id " + signal(a, s_wakeup) + " none " + signal(99999, s_kill) + " unknown " + signal(a, 7) + " state " + get_status(a));

    // EXISTS and GET_STATUS for alive, killed and dead processes.
    signal(c, s_sleep);
    signal(b, s_kill);
    say("exists: a " + exists(a) + " b " + exists(b) + " c " + exists(c) + " 0 " + exists(0) + " family " + exists(type family) + " status b " + get_status(b) + " none " + get_status(99999));
    frame;
    say("b after a frame: exists " + exists(b) + " status " + get_status(b));

    // GET_ID by type, all, a type with none, and again after a FRAME.
    say("get_id idle: " + scan(type idle));
    say("get_id all: " + scan(0));
    say("get_id test_one: " + scan(type test_one));
    n = get_id(type family);
    frame;
    f = get_id(type family);
    say("first family after a frame: " + f.tag + " (was " + n.tag + ")");

    // LET_ME_ALONE: the rest are killed, the caller runs even if asleep.
    signal(id, s_sleep);
    let_me_alone();
    say("let_me_alone: main " + get_status(id) + " a " + get_status(a) + " f " + get_status(f));
    frame;
    say("alone: " + scan(0));

    // The timers: one set by the script goes on from there, one untouched
    // goes on from zero (both read after one frame).
    timer[1] = 500;
    frame;
    t1 = timer[1];
    t2 = timer[2];
    say("timers: set " + (t1 >= 500 && t1 < 1000) + " untouched " + (t2 >= 0 && t2 < 1000));

    // EXIT with a message: the program ends with code 0, the others alive.
    idle("left");
    frame;
    exit("bye");
    say("not printed");
end
