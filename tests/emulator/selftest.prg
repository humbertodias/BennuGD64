// Self test for a port on its target or an emulator (doc/native.md, "Running
// on a target"): the results on screen, with say, and in a file (the first of
// sdmc:/, /dev_hdd0/tmp/ and the current folder that opens), and a hash of
// every line. bgdi on the host gives the expected lines and hash. RAND's
// numbers come from the platform's C library, so only its range is checked.
import "mod_video";
import "mod_text";
import "mod_say";
import "mod_string";
import "mod_math";
import "mod_rand";
import "mod_proc";
import "mod_file";

global
    string lines[31];
    int nlines = 0;
    int hash = 0;
    int ticks[3];
    int done = 0;
end

function add(string s)
private
    int i;
begin
    say(s);
    lines[nlines] = s;
    nlines++;
    for (i = 0; i < len(s); i++)
        hash = (hash * 31 + asc(substr(s, i, 1))) % 1000003;
    end
end

function save_lines(string path)
private
    int f, i;
begin
    f = fopen(path, O_WRITE);
    if (!f) return 0; end
    for (i = 0; i < nlines; i++) fputs(f, lines[i]); end
    fputs(f, "DONE");
    fclose(f);
    return 1;
end

process ticker(int slot, int steps)
begin
    priority = slot;
    while (ticks[slot] < steps)
        ticks[slot]++;
        frame;
    end
end

process main()
private
    int i, a, b, ok;
    float f;
    string s;
    dword u;
begin
    set_mode(320, 240, 16);

    a = -17; b = 5;
    add("int " + (a / b) + " " + (a % b) + " " + (a * b) + " " + (a << 2) + " " + (a >> 1));
    u = 4000000000; f = 7.0 / 2.0;
    add("dword " + u + " f " + f + " " + (f * f) + " " + (1.0 / 3.0));
    s = "  Native Test  ";
    add("str [" + trim(s) + "] " + len(s) + " " + find(s, "Test") + " " + ucase(substr(s, 2, 6)));
    add("fmt " + format(1234567) + " " + format(-9876.5, 1) + " " + lpad("x", 3) + "|");
    add("conv " + itoa(-42) + " " + ftoa(2.5) + " " + atoi("77z") + " " + atof("1.25"));
    add("math " + sqrt(2.0) + " " + pow(2.0, 10.0) + " " + abs(-3.5));
    add("trig " + sin(30000.0) + " " + cos(60000.0));
    add("angle " + fget_angle(0, 0, 100, 100) + " " + fget_dist(0, 0, 3, 4) + " " + get_distx(45000, 100));
    rand_seed(7); ok = 1;
    for (i = 0; i < 200; i++) a = rand(-5, 5); if (a < -5 || a > 5) ok = 0; end end
    add("rand in range " + ok);

    // processes: three tickers, run for a number of frames
    ticker(0, 10); ticker(1, 20); ticker(2, 30);
    for (i = 0; i < 40; i++) frame; end
    add("procs " + ticks[0] + " " + ticks[1] + " " + ticks[2]);

    add("hash " + hash);
    for (i = 0; i < nlines; i++)
        write(0, 4, 4 + i * 12, 0, lines[i]);
    end
    write(0, 4, 200, 0, "DONE");
    // Also to a file, for emulators whose screen cannot be captured: the
    // first path that opens (Switch SD card, PS3 HDD, the current folder).
    if (!save_lines("sdmc:/bennugd64-selftest.txt"))
        if (!save_lines("/dev_hdd0/tmp/bennugd64-selftest.txt"))
            save_lines("bennugd64-selftest.txt");
        end
    end
    done = 1;
    loop frame; end
end
