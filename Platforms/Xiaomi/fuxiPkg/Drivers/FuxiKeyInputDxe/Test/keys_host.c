/** @file
  Host test for FuxiSpmiKeys.h: SPMI APID lookup, key sampling and the debounce/repeat filter, with the arbiter registers replaced by
  plain memory. Build and run on the build host:

    cc -Wall -Wextra -O2 -I.. keys_host.c -o keys_host && ./keys_host

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "../FuxiSpmiKeys.h"

#define CORE_WORDS  (0x3000 / 4)
#define OBS_BASE     0x8000                 // EE 0 channel area
#define OBS_WORDS   (OBS_BASE / 4 + 0x20 * 4)

static uint32_t gCore[CORE_WORDS];
static uint32_t gObs[OBS_WORDS];

static struct fk_arbiter gArbiter;
static struct fk_keys    gKeys;

static uint32_t *channel (int apid)
{
  return gObs + (FK_OBS_EE_STRIDE * 0 + FK_OBS_APID_STRIDE * (uint32_t) apid) / 4;
}

// Queue one register value for the next fk_read8 on that APID: done, no errors, RDATA0 = value.
static void respond (int apid, uint8_t value)
{
  uint32_t *ch = channel (apid);

  ch[FK_STATUS / 4] = FK_STATUS_DONE;
  ch[FK_RDATA0 / 4] = value;
}

static void reset_arbiter (void)
{
  memset (gCore, 0, sizeof (gCore));
  memset (gObs, 0, sizeof (gObs));
  gCore[0]                 = 0x70000000;    // version 7
  gCore[FK_FEATURES / 4]   = 3;             // three APIDs
  // APID 0 = PON (SID 0, PID 0x13), APID 1 = PM8550 GPIO6 (SID 1, PID 0x8d), APID 2 = something else.
  gCore[(FK_APID_MAP + 4 * 0) / 4] = 0x10000000 | (0x013u << 8);
  gCore[(FK_APID_MAP + 4 * 1) / 4] = 0x10000000 | (0x18du << 8);
  gCore[(FK_APID_MAP + 4 * 2) / 4] = 0x10000000 | (0x1234u << 8);
  gArbiter.core = gCore;
  gArbiter.obs  = gObs;
  gArbiter.ee   = 0;
}

static void test_open (void)
{
  reset_arbiter ();
  assert (fk_open (&gArbiter, &gKeys) == 0);
  assert (gKeys.pon == 0);
  assert (gKeys.gpio == 1);

  // No GPIO6 on the arbiter: power and volume down still work.
  reset_arbiter ();
  gCore[FK_FEATURES / 4] = 1;
  assert (fk_open (&gArbiter, &gKeys) == 0);
  assert (gKeys.pon == 0 && gKeys.gpio == -1);

  // No PON: the driver gives up instead of polling a dead channel.
  reset_arbiter ();
  gCore[(FK_APID_MAP + 4 * 0) / 4] = 0x10000000 | (0x777u << 8);
  assert (fk_open (&gArbiter, &gKeys) == 3);

  // Unknown arbiter layout.
  reset_arbiter ();
  gCore[0] = 0x60000000;
  assert (fk_open (&gArbiter, &gKeys) == 1);
  puts ("open: ok");
}

static void test_sample (void)
{
  uint8_t pressed;

  reset_arbiter ();
  assert (fk_open (&gArbiter, &gKeys) == 0);

  // Idle: PON clear, GPIO6 high (active low).
  respond (0, 0x00);
  respond (1, 0x01);
  assert (fk_sample (&gArbiter, &gKeys, &pressed) == 0 && pressed == 0);

  // Power and volume down share the PON status byte.
  respond (0, FK_PON_KPDPWR);
  respond (1, 0x01);
  assert (fk_sample (&gArbiter, &gKeys, &pressed) == 0 && pressed == FK_KEY_POWER);

  respond (0, FK_PON_RESIN);
  respond (1, 0x01);
  assert (fk_sample (&gArbiter, &gKeys, &pressed) == 0 && pressed == FK_KEY_VOLDOWN);

  respond (0, FK_PON_KPDPWR | FK_PON_RESIN);
  respond (1, 0x01);
  assert (fk_sample (&gArbiter, &gKeys, &pressed) == 0 && pressed == (FK_KEY_POWER | FK_KEY_VOLDOWN));

  // Volume up: GPIO6 low is pressed.
  respond (0, 0x00);
  respond (1, 0x00);
  assert (fk_sample (&gArbiter, &gKeys, &pressed) == 0 && pressed == FK_KEY_VOLUP);

  // A failed read reports nothing, even if the previous access saw a key.
  respond (0, 0x00);
  channel (1)[FK_STATUS / 4] = FK_STATUS_DONE | 0x2;
  assert (fk_sample (&gArbiter, &gKeys, &pressed) == 2 && pressed == 0);

  // Without the GPIO APID only the PON keys are reported.
  reset_arbiter ();
  gCore[FK_FEATURES / 4] = 1;
  assert (fk_open (&gArbiter, &gKeys) == 0);
  respond (0, FK_PON_RESIN);
  assert (fk_sample (&gArbiter, &gKeys, &pressed) == 0 && pressed == FK_KEY_VOLDOWN);
  puts ("sample: ok");
}

static void test_filter (void)
{
  struct fk_filter f;
  unsigned           i, out = 0;

  memset (&f, 0, sizeof (f));

  // A single sample is not a press yet; the second identical one reports it once.
  assert (fk_step (&f, FK_KEY_VOLUP, 25, 7) == 0);
  assert (fk_step (&f, FK_KEY_VOLUP, 25, 7) == FK_KEY_VOLUP);
  assert (fk_step (&f, FK_KEY_VOLUP, 25, 7) == 0);

  // Held: first repeat after `delay` identical samples, then every `period`.
  out = 0;
  for (i = 0; i < 25; ++i) {
    out += !!(fk_step (&f, FK_KEY_VOLUP, 25, 7) & FK_KEY_VOLUP);
  }

  assert (out == 1);
  out = 0;
  for (i = 0; i < 7; ++i) {
    out += !!(fk_step (&f, FK_KEY_VOLUP, 25, 7) & FK_KEY_VOLUP);
  }

  assert (out == 1);

  // A bounce (one different sample) swallows the press.
  memset (&f, 0, sizeof (f));
  assert (fk_step (&f, FK_KEY_POWER, 25, 7) == 0);
  assert (fk_step (&f, 0, 25, 7) == 0);
  assert (fk_step (&f, FK_KEY_POWER, 25, 7) == 0);

  // Power never repeats while held; volume keys do.
  memset (&f, 0, sizeof (f));
  out = 0;
  for (i = 0; i < 200; ++i) {
    out += !!(fk_step (&f, FK_KEY_POWER, 25, 7) & FK_KEY_POWER);
  }

  assert (out == 1);
  puts ("filter: ok");
}

int
main (
  void
  )
{
  test_open ();
  test_sample ();
  test_filter ();
  puts ("all tests passed");
  return 0;
}
