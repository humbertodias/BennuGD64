// Drawing in software, without a video mode: maps of 8, 16 and 32 bits and
// palettes (libgrbase), blits with angle, size, mirrors and transparency
// (libblit), primitives (libdraw), the system font (libfont), the effects of
// mod_effects and mod_blendop, paths (mod_path) and encryption (mod_crypt).
// Each part prints a sum of the pixels or bytes it made. With no video mode
// c32() has no pixel format to follow, so the colors are written as numbers:
// c32() for the 32-bit maps (ARGB) and c16() for the 16-bit one (RGB 565).
import "mod_say";
import "mod_map";
import "mod_draw";
import "mod_text";
import "mod_effects";
import "mod_blendop";
import "mod_path";
import "mod_crypt";

// A sum of every pixel of a map, in reading order.
function int map_sum(int graph)
private
    int w, h, px, py, sum;
begin
    w = map_info(0, graph, g_width);
    h = map_info(0, graph, g_height);
    for (py = 0; py < h; py++)
        for (px = 0; px < w; px++)
            sum = (sum * 31 + map_get_pixel(0, graph, px, py)) & 16777215;
        end
    end
    return sum;
end

function int c32(int r, int g, int b)
begin
    return -16777216 | (r << 16) | (g << 8) | b;     // alpha FFh
end

function int c16(int r, int g, int b)
begin
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
end

function int bytes_sum(byte pointer p, int count)
private
    int i, sum;
begin
    for (i = 0; i < count; i++)
        sum = (sum * 31 + p[i]) & 16777215;
    end
    return sum;
end

process main()
private
    int g32, g16, g8, spr, txt, bop, n, px, py;
    char key[7] = "BennuGD!";
    char key3[23] = "BennuGD64 triple key!!!";
    char plain[15] = "sixteen bytes!!!";
    byte coded[15];
    byte back[15];
    int pointer ch;
    int kernel[9] = 1, 2, 1, 2, 4, 2, 1, 2, 1, 16;
    int sharpen[9] = 0, -1, 0, -1, 5, -1, 0, -1, 0, 0;
    int mode;
begin
    // Maps, colors and palettes.
    g32 = new_map(64, 48, 32);
    g16 = new_map(40, 30, 16);
    g8 = new_map(32, 32, 8);
    say("maps " + map_info(0, g32, g_depth) + " " + map_info(0, g16, g_depth) + " " + map_info(0, g8, g_depth)
        + " " + map_exists(0, g32) + map_exists(0, 999));
    map_clear(0, g32, c32(10, 20, 30));
    map_clear(0, g16, c16(0, 0, 128));
    map_clear(0, g8, 0);
    say("clear " + map_sum(g32) + " " + map_sum(g16) + " " + map_sum(g8));

    // Primitives on the 32-bit map.
    drawing_map(0, g32);
    drawing_color(c32(255, 0, 0));
    draw_box(4, 4, 20, 20);
    drawing_color(c32(0, 255, 0));
    draw_line(0, 47, 63, 0);
    draw_rect(30, 2, 60, 12);
    draw_circle(50, 30, 10);
    draw_fcircle(40, 30, 6);
    drawing_color(c32(255, 255, 0));
    draw_curve(2, 40, 20, 10, 40, 46, 62, 30, 3);
    drawing_stipple(252645135);   // 0F0F0F0Fh
    draw_line(0, 24, 63, 24);
    drawing_stipple(-1);
    drawing_alpha(128);
    drawing_color(c32(255, 255, 255));
    draw_box(10, 30, 30, 44);
    drawing_alpha(255);
    map_put_pixel(0, g32, 63, 47, c32(1, 2, 3));
    say("draw " + map_sum(g32) + " pixel " + (map_get_pixel(0, g32, 63, 47) == c32(1, 2, 3)));

    // Primitives on the 8 and 16-bit maps.
    drawing_map(0, g8);
    drawing_color(7);
    draw_fcircle(16, 16, 9);
    drawing_color(0);
    draw_box(14, 2, 18, 30);
    drawing_map(0, g16);
    drawing_color(c16(255, 128, 0));
    draw_box(5, 5, 34, 24);
    say("draw8 " + map_sum(g8) + " draw16 " + map_sum(g16));

    // The system font.
    txt = write_in_map(0, "BennuGD 64!", 0);
    say("text " + map_info(0, txt, g_width) + "x" + map_info(0, txt, g_height) + " "
        + text_width(0, "BennuGD 64!") + " " + text_height(0, "Hg") + " " + map_sum(txt));

    // Blits: plain, rotated and scaled, mirrored, translucent, by blocks.
    spr = new_map(12, 8, 32);
    map_clear(0, spr, c32(0, 200, 255));
    drawing_map(0, spr);
    drawing_color(c32(255, 0, 255));
    draw_box(0, 0, 5, 3);
    map_put_pixel(0, spr, 11, 7, 0);
    map_put(0, g32, spr, 10, 10);
    map_put(0, g32, txt, 30, 38);
    map_xput(0, g32, spr, 45, 20, 45000, 150, 0);
    map_xput(0, g32, spr, 15, 35, 0, 100, b_hmirror);
    map_xput(0, g32, spr, 35, 35, 90000, 70, b_vmirror | b_translucent);
    map_xputnp(0, g32, 0, spr, 55, 40, 30000, 200, 50, 0);
    map_block_copy(0, g32, 0, 0, spr, 2, 2, 6, 4, 0);
    say("blit " + map_sum(g32));
    map_put(0, g16, spr, 20, 15);
    map_xput(0, g16, txt, 20, 25, 180000, 100, b_translucent);
    say("blit16 " + map_sum(g16));

    // Effects: each blur and filter on its own copy. The blurs go by number:
    // BLUR_3x3, BLUR_5x5 and BLUR_5x5_MAP are exported with a lowercase x,
    // which no script can write (the compiler reads names in uppercase).
    for (mode = blur_normal; mode <= 3; mode++)
        n = map_clone(0, g32);
        blur(0, n, mode);
        say("blur " + mode + " " + map_sum(n));
        map_del(0, n);
    end
    n = map_clone(0, g32);
    filter(0, n, &kernel);
    say("filter " + map_sum(n));
    filter(0, n, &sharpen);
    say("sharpen " + map_sum(n));
    map_del(0, n);
    say("8-bit effects " + blur(0, g8, blur_normal) + grayscale(0, g8, gscale_rgb) + filter(0, g8, &kernel));
    blur(0, g32, blur_normal);
    say("blur " + map_sum(g32));
    n = map_clone(0, spr);
    for (mode = gscale_off; mode <= gscale_gb; mode++)
        map_block_copy(0, n, 0, 0, spr, 0, 0, 12, 8, 0);
        grayscale(0, n, mode);
        say("gray " + mode + " " + map_sum(n));
    end
    map_del(0, n);
    grayscale(0, spr, gscale_rgb);
    say("gray " + map_sum(spr));
    rgbscale(0, txt, 0.5, 1.0, 0.25);
    say("rgbscale " + map_sum(txt));

    // Blend operations, on the 16-bit map.
    bop = blendop_new();
    blendop_tint(bop, 0.5, 255, 0, 0);
    blendop_apply(0, g16, bop);
    say("tint " + map_sum(g16));
    blendop_identity(bop);
    blendop_translucency(bop, 0.25);
    blendop_apply(0, g16, bop);
    blendop_grayscale(bop, 1);
    blendop_apply(0, g16, bop);
    say("blendop " + map_sum(g16));
    blendop_free(bop);

    // Paths on the 8-bit map: walls are the nonzero pixels.
    n = path_find(0, g8, 0, 0, 31, 31, 0);
    say("path " + n);
    n = 0;
    while (path_getxy(&px, &py))
        n++;
    end
    say("steps " + n + " end " + px + "," + py);
    say("no diagonals " + path_find(0, g8, 0, 31, 31, 0, pf_nodiag));
    n = 0;
    while (path_getxy(&px, &py))
        n++;
    end
    say("steps " + n);
    say("reverse " + path_find(0, g8, 31, 31, 0, 0, pf_reverse));
    path_getxy(&px, &py);
    say("first " + px + "," + py);
    path_wall(8);
    say("wall 8 " + path_find(0, g8, 0, 0, 31, 31, 0));
    path_wall(1);
    drawing_map(0, g8);
    drawing_color(5);
    draw_box(0, 10, 31, 12);
    say("walled " + path_find(0, g8, 0, 0, 31, 31, 0));

    // Encryption: DES, triple DES and none, there and back.
    ch = crypt_new(crypt_des, &key);
    crypt_encrypt(ch, &plain, &coded, 2);
    crypt_decrypt(ch, &coded, &back, 2);
    say("plain " + bytes_sum(&plain, 16) + " key " + key[0] + key[7] + key3[16]);
    say("des " + bytes_sum(&coded, 16) + " back " + (bytes_sum(&back, 16) == bytes_sum(&plain, 16)));
    crypt_del(ch);
    crypt_encrypt(crypt_3des, &key3, &plain, &coded, 2);
    crypt_decrypt(crypt_3des, &key3, &coded, &back, 2);
    say("3des " + bytes_sum(&coded, 16) + " back " + (bytes_sum(&back, 16) == bytes_sum(&plain, 16)));

    // Maps go away.
    map_del(0, spr);
    say("deleted " + map_exists(0, spr) + map_exists(0, g32));
end
