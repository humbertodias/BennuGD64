// mod_mathi (bgdcore), which only shared builds have: compare_interpreters.cmake
// -DSHARED=ON runs it, tests/native (static) does not. COS to ATAN2 are
// declared to return a float but return an int (degrees times 1000 in, times
// 1000 out); the raw value is printed through a pointer, as it is.
import "mod_say";
import "mod_mathi";

process main()
private
    int i;
    float f;
    int pointer bits;
    string line;
begin
    bits = &f;
    line = "cos";  for (i = -360000; i <= 360000; i += 45000) f = cos(i);  line += " " + *bits; end say(line);
    line = "sin";  for (i = -360000; i <= 360000; i += 45000) f = sin(i);  line += " " + *bits; end say(line);
    line = "tan";  for (i = -180000; i <= 180000; i += 30000) f = tan(i);  line += " " + *bits; end say(line);
    line = "asin"; for (i = -2; i <= 2; i++) f = asin(i); line += " " + *bits; end say(line);
    line = "acos"; for (i = -2; i <= 2; i++) f = acos(i); line += " " + *bits; end say(line);
    line = "atan"; for (i = -2; i <= 2; i++) f = atan(i); line += " " + *bits; end say(line);
    f = atan2(1, 1);  line = "atan2 " + *bits;
    f = atan2(-1, 0); line += " " + *bits;
    f = atan2(0, 0);  line += " " + *bits; say(line);
    // the ones mod_math also has
    say("abs " + abs(-2.5) + " pow " + pow(2.0, 10.0) + " sqrt " + sqrt(2.0));
    say("isinf " + isinf(pow(10.0, 40.0)) + " isnan " + isnan(sqrt(-1.0)) + " finite " + finite(1.0));
    say("fget_angle " + fget_angle(0, 0, 100, 100) + " " + fget_angle(0, 0, 0, 10) + " " + fget_angle(0, 0, -5, 0));
    say("fget_dist " + fget_dist(0, 0, 3, 4) + " near " + near_angle(350000, 10000, 5000) + " " + near_angle(10000, 350000, 30000));
    say("dist " + get_distx(45000, 100) + " " + get_disty(45000, 100) + " " + get_distx(180000, 7) + " " + get_disty(-90000, 7));
end
