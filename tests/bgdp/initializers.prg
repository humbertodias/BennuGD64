// The constants that initialize variables, size arrays and name values are
// stored in the DCB's data, not run: bgdc must not leave their code in the
// process compiled before them (tests/bgdp.py: END is each process's last
// instruction).
import "mod_say";

function int one()
begin
    return 1;
end

const
    LIMIT = 4 + 3;
end

process worker()
private
    int start = 7;
    float speed = 2.5;
    string name = "w";
    int list[LIMIT - 1] = 1, 2, 3;
    int size = LIMIT * 2;
begin
    say(name + " " + (start + list[2] + size + one()) + " " + speed);
end

begin
    worker();
end
