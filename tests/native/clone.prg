// CLONE, process types, get_id, frame percentages and CALL/NCALL subroutines.
import "mod_say";
import "mod_proc";

process twin()
private
    int copy;
begin
    clone
        copy = 1;
    end
    say("twin copy " + copy);
end

process ticker()
begin
    frame(200);
    say("ticker after 200%");
    frame(50);
    frame(50);
    say("ticker after 2x50%");
end

process main()
private
    int n, tid;
begin
    twin();
    ticker();
    ticker();
    while (tid = get_id(type ticker))
        n++;
    end
    say("tickers " + n);
    call sub;
    say("after sub");
    frame; frame; frame;
    return;
sub:
    say("in sub");
    return;
end
