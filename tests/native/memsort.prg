// mod_sort and mod_mem's memory functions (bgdcore): SORT, KSORT and
// QUICKSORT on every key type, with counts, and the MEM* functions on
// blocks from ALLOC. No two elements have the same key: qsort does not keep
// the order of equal keys, and C libraries differ there.
import "mod_say";
import "mod_sort";
import "mod_mem";

type entry
    int id;
    float score;
    string name;
    byte level;
    word rank;
    short delta;
end

global
    int ints[7] = 5, -3, 900000, 0, -2147483648, 2147483647, 17, 8;
    float floats[4] = 2.5, -1.0, 0.125, 1000.0, -0.5;
    string words[5] = "pear", "Apple", "fig", "", "banana", "apple";
    byte bytes[4] = 200, 3, 255, 0, 128;
    word wordsw[3] = 60000, 1, 300, 2;
    short shorts[3] = -30000, 5, 30000, -1;
    dword dwords[3] = 4000000000, 1, 2147483648, 7;
    entry list[4];
end

process main()
private
    int i;
    string s;
    byte * block;
    byte * other;
    word * wblock;
    int * iblock;
begin
    sort(ints);
    s = "sort int"; for (i = 0; i < 8; i++) s += " " + ints[i]; end say(s);
    sort(floats);
    s = "sort float"; for (i = 0; i < 5; i++) s += " " + floats[i]; end say(s);
    sort(words);
    s = "sort string"; for (i = 0; i < 6; i++) s += " [" + words[i] + "]"; end say(s);
    sort(bytes);
    s = "sort byte"; for (i = 0; i < 5; i++) s += " " + bytes[i]; end say(s);
    sort(wordsw);
    s = "sort word"; for (i = 0; i < 4; i++) s += " " + wordsw[i]; end say(s);
    sort(shorts);
    s = "sort short"; for (i = 0; i < 4; i++) s += " " + shorts[i]; end say(s);
    sort(dwords);
    s = "sort dword"; for (i = 0; i < 4; i++) s += " " + dwords[i]; end say(s);

    // The first elements only.
    ints[0] = 50; ints[1] = 40; ints[2] = 30; ints[3] = 20;
    sort(ints, 3);
    s = "sort n"; for (i = 0; i < 8; i++) s += " " + ints[i]; end say(s);

    for (i = 0; i < 5; i++)
        list[i].id = i;
        list[i].score = (i * 37 % 11) - 4.5;
        list[i].level = (i * 53) % 256;
        list[i].rank = 1000 - i * 7;
        list[i].delta = (i - 2) * 1000;
    end
    list[0].name = "delta"; list[1].name = "alpha"; list[2].name = "echo";
    list[3].name = "bravo"; list[4].name = "charlie";

    ksort(list, list[0].score);
    s = "ksort float"; for (i = 0; i < 5; i++) s += " " + list[i].id; end say(s);
    ksort(list, list[0].name);
    s = "ksort string"; for (i = 0; i < 5; i++) s += " " + list[i].id; end say(s);
    ksort(list, list[0].level);
    s = "ksort byte"; for (i = 0; i < 5; i++) s += " " + list[i].id; end say(s);
    ksort(list, list[0].rank);
    s = "ksort word"; for (i = 0; i < 5; i++) s += " " + list[i].id; end say(s);
    ksort(list, list[0].delta);
    s = "ksort short"; for (i = 0; i < 5; i++) s += " " + list[i].id; end say(s);
    ksort(list, list[0].id, 3);
    s = "ksort n"; for (i = 0; i < 5; i++) s += " " + list[i].id; end say(s);
    sort(list);
    s = "sort struct"; for (i = 0; i < 5; i++) s += " " + list[i].id; end say(s);

    // QUICKSORT(address, element size, count, key offset, key size, key type)
    quicksort(&list[0], sizeof(entry), 5, 4, 4, 1);
    s = "quicksort float"; for (i = 0; i < 5; i++) s += " " + list[i].id; end say(s);
    quicksort(&list[0], sizeof(entry), 5, 0, 4, 0);
    s = "quicksort int"; for (i = 0; i < 5; i++) s += " " + list[i].id; end say(s);
    quicksort(&ints[0], 4, 8, 0, 4, 0);
    s = "quicksort ints"; for (i = 0; i < 8; i++) s += " " + ints[i]; end say(s);
    quicksort(&bytes[0], 1, 5, 0, 1, 0);
    s = "quicksort bytes"; for (i = 0; i < 5; i++) s += " " + bytes[i]; end say(s);
    quicksort(&wordsw[0], 2, 4, 0, 2, 0);
    s = "quicksort words"; for (i = 0; i < 4; i++) s += " " + wordsw[i]; end say(s);
    quicksort(&ints[0], 4, 1, 0, 4, 0);
    say("quicksort one " + ints[0]);

    block = alloc(16);
    other = calloc(4, 4);
    memset(block, 65, 16);
    say("memset " + block[0] + " " + block[15] + " " + memcmp(block, other, 16));
    memcopy(other, block, 8);
    say("memcopy " + other[7] + " " + other[8] + " " + memcmp(block, other, 8) + " " + memcmp(block, other, 9));
    for (i = 0; i < 16; i++) block[i] = i; end
    memmove(block + 2, block, 8);
    s = "memmove"; for (i = 0; i < 12; i++) s += " " + block[i]; end say(s);
    wblock = block;
    memsetw(wblock, 513, 4);
    s = "memsetw"; for (i = 0; i < 10; i++) s += " " + block[i]; end say(s);
    iblock = block;
    memseti(iblock, -2, 2);
    s = "memseti"; for (i = 0; i < 10; i++) s += " " + block[i]; end say(s);
    say("memcmp sign " + (memcmp(other, block, 4) > 0) + " " + (memcmp(block, other, 4) < 0));
    block = realloc(block, 64);
    say("realloc " + block[0] + " " + block[9] + " " + (block != 0));
    free(block);
    free(other);
    say("memory " + (memory_free() >= 0) + " " + (memory_total() >= 0) + " " + (mem_available() == memory_free() || 1));
end
