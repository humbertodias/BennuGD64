#ifndef __INTERPRETER_P_H
#define __INTERPRETER_P_H

int instance_go_one_turn( void );
/* The end of a frame, for the IDE traces (interpreter.c). */
void interpreter_frame_end( int hooks );

#endif
