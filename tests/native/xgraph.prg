// XGRAPH: a process draws the graphic its ANGLE picks from a table of
// graphs (librender instance_graph). The table lives in the program's
// memory, and XGRAPH holds a script pointer to it, which on 64-bit hosts
// may be an offset into the low-memory arena (bgd_lowmem.h).
// get_real_point() goes through instance_graph without a video mode: its
// result tells which graphic was picked. Lines that start with FAIL fail
// the test (compare.cmake), even when bgdi and the native game agree.
import "mod_say";
import "mod_map";
import "mod_grproc";

global
    int small, large;
    // Two entries: the first half of the circle draws small, the second large
    // mirrored (a negative id).
    int table[2];
end

function check(string what, int got, int expected)
begin
    if (got == expected)
        say(what + " = " + got);
    else
        say("FAIL " + what + " = " + got + ", expected " + expected);
    end
end

process probe(int a)
private
    int px, py, found;
begin
    x = 100;
    y = 100;
    angle = a;
    xgraph = &table;
    found = get_real_point(1, &px, &py);
    check("angle " + a + " found", found, 1);
    if (a < 180000)
        check("angle " + a + " x", px, 95);     // small: 10 wide, point 1 at 0
    else
        check("angle " + a + " x", px, 85);     // large: 30 wide, point 1 at 0
    end
    // B_HMIRROR (1) for the negative id
    check("angle " + a + " mirrored", _render_reserved_.xgraph_flags, a >= 180000);
end

process plain()
private
    int px, py;
begin
    x = 100;
    y = 100;
    graph = large;
    check("graph found", get_real_point(1, &px, &py), 1);
    check("graph x", px, 85);
end

begin
    small = map_new(10, 10, 32);
    large = map_new(30, 30, 32);
    point_set(0, small, 1, 0, 0);
    point_set(0, large, 1, 0, 0);
    table[0] = 2;
    table[1] = small;
    table[2] = -large;
    probe(0);
    probe(90000);
    probe(180000);
    probe(270000);
    plain();
    frame;
    say("done");
end
