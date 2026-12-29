/* luvshack.exe: starts the host (psx.dll) with the game. */
#include "psxpc.h"

extern char __ImageBase; /* the start of this executable, from the linker */

void func_8006D00C(void); /* the game, which the PS1's main() calls with the stack moved */
void pc_read_program_data(void);

int pc_hide_loading;

static void run(void)
{
    pc_hide_loading = psx_setting("hide_loading", 1) != 0;
    pc_read_program_data();
    func_8006D00C();
}

int main(int argc, char **argv)
{
    return psx_main(argc, argv, run, &__ImageBase);
}
