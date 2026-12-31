// mod_math (bgdcore): every function, with edge cases. Its output must not
// change when a function moves to bgdcore or the native code calls it directly.
import "mod_say";
import "mod_math";

global
    float f;
    float big = 1000000000.0;
    int n;
end

process main()
private
    float a;
    int i;
begin
    say("abs " + abs(-2.5) + " " + abs(3.25) + " " + abs(0.0));
    say("pow " + pow(2.0, 10.0) + " " + pow(9.0, 0.5) + " " + pow(2.0, -2.0));
    say("sqrt " + sqrt(2.0) + " " + sqrt(1000000.0));
    for (i = -360000; i <= 360000; i += 45000)
        say("trig " + i + " " + cos(i) + " " + sin(i) + " " + tan(i));
    end
    say("inverse " + acos(0.5) + " " + asin(0.5) + " " + atan(1.0) + " " + atan2(1.0, -1.0) + " " + atan2(-1.0, 0.0));
    a = sqrt(-1.0);
    say("nan " + isnan(a) + " inf " + isinf(big * big * big * big * big) + " finite " + finite(1.0) + " " + finite(big * big * big * big * big) + " " + isnan(1.0));
    say("fget_angle " + fget_angle(0, 0, 100, 0) + " " + fget_angle(0, 0, 0, 100) + " " + fget_angle(0, 0, 0, -100)
        + " " + fget_angle(0, 0, -100, 50) + " " + fget_angle(10, 20, 30, 40));
    say("fget_angle far " + fget_angle(-2000000000, 0, 2000000000, 1000));
    say("fget_dist " + fget_dist(0, 0, 3, 4) + " " + fget_dist(-5, -5, 5, 5) + " " + fget_dist(-2000000000, 0, 2000000000, 0));
    // Past the int range the distance saturates, the same on every CPU
    if (fget_dist(-2000000000, 0, 2000000000, 0) != 2147483647) say("FAIL fget_dist does not saturate"); end
    say("near_angle " + near_angle(10000, 350000, 5000) + " " + near_angle(350000, 10000, 5000)
        + " " + near_angle(0, 90000, 100000) + " " + near_angle(90000, 0, 1000) + " " + near_angle(359000, 1000, 500));
    for (i = 0; i < 360000; i += 30000)
        say("dist " + i + " " + get_distx(i, 1000) + " " + get_disty(i, 1000));
    end
    say("dist big " + get_distx(45000, 2000000000) + " " + get_disty(-45000, 2000000000));
    // The values in variables, so the compiler does not fold anything.
    f = 0.1; n = 7;
    for (i = 0; i < 5; i++)
        f = f * 3.7 + n;
        say("loop " + f + " " + sqrt(f) + " " + sin(f * 1000) + " " + get_distx(i * 12345, n * 1000));
    end
end
