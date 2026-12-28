//
//	ID Engine
//	ID_IN.c - Input Manager
//	v1.0d1
//	By Jason Blochowiak
//

//
//	This module handles dealing with the various input devices
//
//	Depends on: Memory Mgr (for demo recording), Sound Mgr (for timing stuff),
//				User Mgr (for command line parms)
//
//	Globals:
//		LastScan - The keyboard scan code of the last key pressed
//		LastASCII - The ASCII value of the last key pressed
//	DEBUG - there are more globals
//

#include "wl_def.h"
/*
=============================================================================

					GLOBAL VARIABLES

=============================================================================
*/

//
// configuration variables
//
volatile boolean	Paused;

/*
=============================================================================

					LOCAL VARIABLES

=============================================================================
*/


static	boolean		IN_Started;

static	Direction	DirTable[] =		// Quick lookup for total direction
{
    dir_NorthWest,	dir_North,	dir_NorthEast,
    dir_West,		dir_None,	dir_East,
    dir_SouthWest,	dir_South,	dir_SouthEast
};

///////////////////////////////////////////////////////////////////////////
//
//	IN_GetJoyDelta() - Returns the relative movement of the specified
//		joystick (from +/-127)
//
///////////////////////////////////////////////////////////////////////////
void IN_GetJoyDelta(int *dx,int *dy)
{
    if(!joypad_is_connected(JOYPAD_PORT_1))
    {
        *dx = *dy = 0;
        return;
    }

    joypad_inputs_t inputs = joypad_get_inputs(JOYPAD_PORT_1);

    int x = inputs.stick_x;
    int y = inputs.stick_y;
    if (abs(x) < 7)
      x = 0;
    if (abs(y) < 7)
      y = 0;
    *dx = CLAMP(x * (stickadjustment + 8) / 32, -127, 127);
    *dy = CLAMP(-y * (stickadjustment + 8) / 32, -127, 127);
}

static void PollJoypad(bool repaint)
{
    joypad_poll();
    uint16_t held = joypad_get_buttons(JOYPAD_PORT_1).raw;
    if ((held & POV_CHORD) == POV_CHORD || perfov_claimed ||
        (perfov_visible && (held & POV_PAGE_BITS)))
    {
        if (PerfOverlayPad(held, joypad_get_buttons_pressed(JOYPAD_PORT_1).raw) && repaint)
            VW_UpdateScreen();  // Only redraw here if the caller is blocking on a complete picture.
    }
}

static void WaitForInput(bool repaint)
{
    uint16_t prev = IN_Buttons().raw;
    do {
        PollJoypad(repaint);
    } while (IN_Buttons().raw == prev);
}

static void PollInput(bool repaint)
{
  PollJoypad(repaint);
  // Poll audio here so that sound can be played while waiting for input
  // (such as the intro screen)
  SD_Poll();
}

void IN_ProcessEvents()
{
    PollInput(false);
}

joypad_8way_t IN_Direction(void)
{
    if (!perfov_claimed)
        return joypad_get_direction(JOYPAD_PORT_1, JOYPAD_2D_LH);

    // Match JOYPAD_2D_LH: stick takes precedence over the filtered D-Pad.
    joypad_8way_t stick = joypad_get_direction(JOYPAD_PORT_1, JOYPAD_2D_STICK);
    if (stick != JOYPAD_8WAY_NONE)
        return stick;
    switch (IN_Buttons().raw & (POV_UP | POV_DOWN | POV_LEFT | POV_RIGHT))
    {
        case POV_UP:                return JOYPAD_8WAY_UP;
        case POV_UP | POV_LEFT:     return JOYPAD_8WAY_UP_LEFT;
        case POV_UP | POV_RIGHT:    return JOYPAD_8WAY_UP_RIGHT;
        case POV_DOWN:              return JOYPAD_8WAY_DOWN;
        case POV_DOWN | POV_LEFT:   return JOYPAD_8WAY_DOWN_LEFT;
        case POV_DOWN | POV_RIGHT:  return JOYPAD_8WAY_DOWN_RIGHT;
        case POV_LEFT:              return JOYPAD_8WAY_LEFT;
        case POV_RIGHT:             return JOYPAD_8WAY_RIGHT;
        default:                    return JOYPAD_8WAY_NONE;
    }
}


///////////////////////////////////////////////////////////////////////////
//
//	IN_Startup() - Starts up the Input Mgr
//
///////////////////////////////////////////////////////////////////////////
void
IN_Startup(void)
{
	if (IN_Started)
		return;

    IN_Started = true;
}

///////////////////////////////////////////////////////////////////////////
//
//	IN_Shutdown() - Shuts down the Input Mgr
//
///////////////////////////////////////////////////////////////////////////
void
IN_Shutdown(void)
{
	if (!IN_Started)
		return;

	IN_Started = false;
}



///////////////////////////////////////////////////////////////////////////
//
//	IN_ReadControl() - Reads the device associated with the specified
//		player and fills in the control info struct
//
///////////////////////////////////////////////////////////////////////////
void
IN_ReadControl(int player,ControlInfo *info)
{
  int			dx,dy;
  Motion		mx,my;

  dx = dy = 0;
  mx = my = motion_None;

  IN_ProcessEvents();

  joypad_8way_t dir = IN_Direction();

  if (dir == JOYPAD_8WAY_UP_LEFT)
    mx = motion_Left,my = motion_Up;
  else if (dir == JOYPAD_8WAY_UP_RIGHT)
    mx = motion_Right,my = motion_Up;
  else if (dir == JOYPAD_8WAY_DOWN_LEFT)
    mx = motion_Left,my = motion_Down;
  else if (dir == JOYPAD_8WAY_DOWN_RIGHT)
    mx = motion_Right,my = motion_Down;
  else if (dir == JOYPAD_8WAY_UP)
    my = motion_Up;
  else if (dir == JOYPAD_8WAY_DOWN)
    my = motion_Down;
  else if (dir == JOYPAD_8WAY_LEFT)
    mx = motion_Left;
  else if (dir == JOYPAD_8WAY_RIGHT)
    mx = motion_Right;

  joypad_buttons_t pad = IN_ButtonsPressed();

  dx = mx * 127;
  dy = my * 127;

  info->x = dx;
  info->xaxis = mx;
  info->y = dy;
  info->yaxis = my;
  info->confirm = pad.a;
  info->cancel = pad.b;
  info->dir = DirTable[((my + 1) * 3) + (mx + 1)];
}

///////////////////////////////////////////////////////////////////////////
//
//	IN_Ack() - waits for a button or key press.  If a button is down, upon
// calling, it must be released for it to be recognized
//
///////////////////////////////////////////////////////////////////////////

void IN_StartAck(void)
{
    IN_ProcessEvents();
}


static boolean CheckAck(bool repaint)
{
    // see if something has been pressed
    uint16_t buttons = IN_ButtonsPressed().raw;

    for(int i = 0; i < 16; i++)
    {
        uint16_t bit = 1 << i;
        if(buttons & bit)
        {
            // Wait until button has been released
            do
            {
                WaitForInput(repaint);
                buttons = IN_Buttons().raw;
            }
            while(buttons & bit);

            return true;
        }
    }

    PollInput(repaint);

    return false;
}

boolean IN_CheckAck (void)
{
    return CheckAck(false);
}

void IN_Ack (void)
{
    PollInput(true);

    do
    {
        WaitForInput(true);
    }
    while(!CheckAck(true));
}


///////////////////////////////////////////////////////////////////////////
//
//	IN_UserInput() - Waits for the specified delay time (in ticks) or the
//		user pressing a key or a mouse button. If the clear flag is set, it
//		then either clears the key or waits for the user to let the mouse
//		button up.
//
///////////////////////////////////////////////////////////////////////////
boolean IN_UserInput(longword delay)
{
	uint64_t	lasttime;

	lasttime = GetTimeCount();
	PollInput(true);
	do
	{
		if (CheckAck(true))
		{
			return true;
		}
	} while (GetTimeCount() - lasttime < delay);
	return(false);
}

//===========================================================================
