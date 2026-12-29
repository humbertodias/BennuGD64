// Integer, unsigned, word, byte and float arithmetic, comparisons and conversions.
import "mod_say";

global
    int a = 17;
    int b = -5;
    dword ua = 4000000000;
    word w = 65530;
    byte by = 250;
    float f = 2.5;
    float g = -0.75;
end

process main()
private
    int i;
    float x;
    word w2;
    byte b2;
begin
    say("add " + (a + b) + " sub " + (a - b) + " mul " + (a * b));
    say("div " + (a / b) + " mod " + (a % b) + " neg " + (-a));
    say("shl " + (a << 3) + " shr " + (a >> 2) + " band " + (a & 12) + " bor " + (a | 64) + " bxor " + (a ^ 255) + " bnot " + (~a));
    say("cmp " + (a > b) + (a < b) + (a >= 17) + (a <= 16) + (a == 17) + (a != 17));
    say("logic " + (a && b) + (a || 0) + (0 ^^ 1) + (!a));
    say("unsigned " + ua + " " + (ua / 3) + " " + (ua % 7) + " " + (ua > 1));
    w2 = w + 10;
    b2 = by + 10;
    say("word " + w + " " + w2 + " byte " + by + " " + b2);
    w += 3; by -= 1;
    say("word op " + w + " byte op " + by);
    say("float " + (f * g) + " " + (f / 2) + " " + (f + g) + " " + (f - g) + " " + (-f));
    say("fcmp " + (f > g) + (f < g) + (f == 2.5) + (f != 2.5));
    x = a; i = f * 3;
    say("conv " + x + " " + i);
    i = 10;
    i += 5; say("+= " + i);
    i -= 3; say("-= " + i);
    i *= 4; say("*= " + i);
    i /= 6; say("/= " + i);
    i %= 5; say("%= " + i);
    i |= 8; say("|= " + i);
    i &= 12; say("&= " + i);
    i ^= 3; say("^= " + i);
    i <<= 2; say("<<= " + i);
    i >>= 1; say(">>= " + i);
    say("inc " + (i++) + " " + i + " " + (++i) + " " + (i--) + " " + (--i));
end
