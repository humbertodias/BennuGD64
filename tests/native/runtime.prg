// The base of the runtime: fixed point and its sine tables (ADVANCE,
// XADVANCE, GET_ANGLE, GET_DIST of mod_grproc, without a video mode), a
// function that waits frames while its caller waits for its value, with
// ONEXIT, one that ends at once, and what the start of the program sets
// (OS_ID, ARGC).
import "mod_say";
import "mod_grproc";
import "mod_proc";

global
    int turn;
end

process target(int px, int py)
begin
    x = px;
    y = py;
    loop
        frame;
    end
end

// Waits two frames and gives a value; its caller waits for it.
function int slow(int v)
begin
    frame;
    frame;
    return v * 2;
onexit
    say("  onexit slow " + v + " at turn " + turn);
end

// Ends at once and runs its ONEXIT.
function int quick(int v)
begin
    return v + 1;
onexit
    say("  onexit quick " + v);
end

process ticker()
begin
    priority = 50;
    loop
        turn++;
        frame;
    end
end

process main()
private
    int a, t, r;
    string s;
end
begin
    priority = 10;
    ticker();

    // ADVANCE in each direction, and XADVANCE with its own angle.
    s = "advance";
    for (a = 0; a < 360000; a += 30000)
        x = 1000; y = 1000; angle = a;
        advance(100);
        s += " " + x + "," + y;
    end
    say(s);
    s = "xadvance";
    for (a = -90000; a <= 90000; a += 45000)
        x = 0; y = 0; angle = 12345;
        xadvance(a, 1000);
        s += " " + x + "," + y + "/" + angle;
    end
    say(s);

    // GET_ANGLE and GET_DIST to processes around.
    x = 0; y = 0;
    s = "to targets";
    t = target(300, 0);   s += " " + get_angle(t) + ":" + get_dist(t);
    t = target(0, -300);  s += " " + get_angle(t) + ":" + get_dist(t);
    t = target(-120, 50); s += " " + get_angle(t) + ":" + get_dist(t);
    t = target(77, 99);   s += " " + get_angle(t) + ":" + get_dist(t);
    say(s);
    signal(type target, s_kill);

    // A function that waits frames: the caller waits for its value.
    frame;
    say("before slow at turn " + turn);
    r = slow(21);
    say("slow gave " + r + " at turn " + turn);
    r = quick(r);
    say("quick gave " + r + " at turn " + turn);

    // What the start of the program set.
    say("os_id " + os_id + " argc set " + (argc >= 1));
    let_me_alone();
end
