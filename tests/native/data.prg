// Arrays, structs, pointers and typed memory.
import "mod_say";
import "mod_mem";

type point
    int x, y;
end

global
    point pts[2];
    int matrix[2][2];
    struct pair
        int first;
        string second;
    end
end

process main()
private
    int * p;
    point * pp;
    int i, j;
    int arr[4];
begin
    for (i = 0; i < 3; i++)
        pts[i].x = i * 10;
        pts[i].y = i * 20;
    end
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            matrix[i][j] = i * 3 + j;
        end
    end
    say("pts " + pts[0].x + "," + pts[1].y + "," + pts[2].x);
    say("matrix " + matrix[1][2] + " " + matrix[2][0]);
    pair.first = 7; pair.second = "seven";
    say("pair " + pair.first + " " + pair.second);
    p = &arr[0];
    for (i = 0; i < 5; i++) p[i] = i * i; end
    say("ptr " + arr[0] + " " + arr[2] + " " + arr[4] + " " + *p + " " + *(p + 3));
    pp = &pts[1];
    pp.x = 99;
    say("struct ptr " + pts[1].x + " " + pp.y);
    say("sizeof " + sizeof(point) + " " + sizeof(arr));
end
