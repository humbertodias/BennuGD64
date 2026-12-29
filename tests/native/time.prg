// mod_time (bgdcore): TIME and FTIME. Fixed timestamps, so the output depends
// only on the time zone, the same for bgdi and the native build; formats that
// pass through, % at the end, a result too long for the buffer, before 1970.
import "mod_say";
import "mod_time";
import "mod_string";

process main()
private
    int t;
    string longf;
begin
    t = time();
    say("time sane " + (t > 1700000000));
    say("date [" + ftime("%Y-%m-%d", 0) + "] [" + ftime("%Y-%m-%d", 1000000000) + "] [" + ftime("%Y", 2147483647) + "]");
    say("parts [" + ftime("%j %w %y", 1234567890) + "] [" + ftime("%%", 0) + "] [" + ftime("", 0) + "] [" + ftime("plain", 0) + "]");
    say("before 1970 [" + ftime("%Y", -86400 * 400) + "]");
    longf = "%Y%Y%Y%Y%Y%Y%Y%Y%Y%Y%Y%Y%Y%Y%Y%Y%Y%Y%Y%Y%Y%Y%Y%Y%Y%Y%Y%Y%Y%Y%Y%Y%Y";
    say("too long [" + ftime(longf, 0) + "] fits " + len(ftime("%Y%Y%Y%Y%Y%Y%Y%Y", 0)));
    // the hour depends on the time zone, but bgdi and the native game share it
    say("hms " + len(ftime("%H:%M:%S", 1000000000)));
end
