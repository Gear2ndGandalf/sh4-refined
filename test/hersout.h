// hersout.h (v3.105.0 EILEEN WPN): the drop tests older than Playable Eileen's five weapons count Henry's 34 items alone, as the game does while hers
// are out (wtstore.inc WtSupplyShares zeroes her shares then). The including test defines WT_CONST empty before weights_sim.h and calls HersOut()
// first in main. Hers with their own shares: rzhers_test.c.
#pragma once
static void HersOut(void)
{
    int i;
    for (i = WT_N_HENRY; i < WT_N_SUPPLY; ++i) kWtDefSupply[i] = 0;
}
