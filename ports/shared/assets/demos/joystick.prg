import "mod_joy";
import "mod_key";
import "mod_text";
import "mod_video";

process joy_panel(id, x)
private
    int i;
    int njoys;
    int ready;
    int buttons;
    int button_id[32];
    int state[32];
    int dir_up;
    int dir_down;
    int dir_left;
    int dir_right;
    int hat;
    string status;
begin

    if (id == 0)
        write(0, x + 10, 10, 0, "Joystick 0:");
    else
        write(0, x + 10, 10, 0, "Joystick 1:");
    end

    status = "Waiting for joystick...";
    write_string(0, x + 10, 24, 0, &status);

    loop

        njoys = joy_numjoysticks();

        if (id >= njoys)

            status = "Waiting for joystick...";
            dir_up = 0;
            dir_down = 0;
            dir_left = 0;
            dir_right = 0;

            for (i = 0; i < buttons && i < 32; i++)
                state[i] = 0;
            end

        else

            if (ready == 0)

                ready = 1;
                status = joy_name(id);
                if (status == "")
                    if (id == 0)
                        status = "Joystick 0";
                    else
                        status = "Joystick 1";
                    end
                end

                write(0, x + 10, 42, 0, "Up");
                write_int(0, x + 40, 42, 0, &dir_up);
                write(0, x + 70, 42, 0, "Down");
                write_int(0, x + 110, 42, 0, &dir_down);
                write(0, x + 160, 42, 0, "Left");
                write_int(0, x + 200, 42, 0, &dir_left);
                write(0, x + 240, 42, 0, "Right");
                write_int(0, x + 285, 42, 0, &dir_right);

                buttons = joy_numbuttons(id);

                for (i = 0; i < buttons && i < 32; i++)

                    button_id[i] = i;
                    state[i] = joy_getbutton(id, i);

                    if (i < 16)

                        write(0, x + 10, 62 + i * 10, 0, "Button");
                        write_int(0, x + 65, 62 + i * 10, 0, 0, &button_id[i]);
                        write(0, x + 85, 62 + i * 10, 0, 0, ":");
                        write_int(0, x + 100, 62 + i * 10, 0, 0, &state[i]);

                    else

                        write(0, x + 160, 62 + (i - 16) * 10, 0, "Button");
                        write_int(0, x + 215, 62 + (i - 16) * 10, 0, 0, &button_id[i]);
                        write(0, x + 235, 62 + (i - 16) * 10, 0, 0, ":");
                        write_int(0, x + 250, 62 + (i - 16) * 10, 0, 0, &state[i]);

                    end

                end

            end

            dir_up = 0;
            dir_down = 0;
            dir_left = 0;
            dir_right = 0;

            if (joy_numaxes(id) > 0)
                if (joy_getaxis(id, 0) < -16384) dir_left = 1; end
                if (joy_getaxis(id, 0) > 16384) dir_right = 1; end
            end

            if (joy_numaxes(id) > 1)
                if (joy_getaxis(id, 1) < -16384) dir_up = 1; end
                if (joy_getaxis(id, 1) > 16384) dir_down = 1; end
            end

            if (joy_numhats(id) > 0)
                hat = joy_gethat(id, 0);
                if (hat BAND JOY_HAT_UP) dir_up = 1; end
                if (hat BAND JOY_HAT_DOWN) dir_down = 1; end
                if (hat BAND JOY_HAT_LEFT) dir_left = 1; end
                if (hat BAND JOY_HAT_RIGHT) dir_right = 1; end
            end

            if (buttons > 12)
                if (joy_getbutton(id, 12)) dir_up = 1; end
                if (joy_getbutton(id, 13)) dir_down = 1; end
                if (joy_getbutton(id, 14)) dir_left = 1; end
                if (joy_getbutton(id, 15)) dir_right = 1; end
            end

            for (i = 0; i < buttons && i < 32; i++)
                state[i] = joy_getbutton(id, i);
            end

        end

        frame;

    end

end

begin

    set_mode(640, 240, 16);
    set_fps(30, 0);

    joy_panel(0, 0);
    joy_panel(1, 320);

    repeat
        frame;
    until (key(_ESC));

end
