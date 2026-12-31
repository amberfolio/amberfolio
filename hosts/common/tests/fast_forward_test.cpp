// SPDX-License-Identifier: AGPL-3.0-only
//
// Fast-forward's bookkeeping (#695): whose the key is, when the pace goes
// up, and everything that brings it back.

#include "amberfolio/host/fast_forward.h"

#include "amberfolio/machine/attention.h"
#include "gtest/gtest.h"

namespace amberfolio::host {
namespace {

using machine::attention;

fast_forward switched_on() {
  fast_forward it;
  it.set_on(true);
  return it;
}

TEST(FastForward, OffTheKeyIsTheMachines) {
  fast_forward it;
  EXPECT_FALSE(it.on());
  EXPECT_FALSE(it.key(true, false));
  EXPECT_FALSE(it.key(true, true));
  EXPECT_EQ(it.rate(attention::none), 1U);
  EXPECT_FALSE(it.key(false, false));
  EXPECT_FALSE(it.running());
  EXPECT_EQ(it.starts(), 0U);
}

TEST(FastForward, APressStartsItAndTheNextOneStopsIt) {
  fast_forward it = switched_on();
  EXPECT_EQ(it.rate(attention::none), 1U);
  EXPECT_TRUE(it.key(true, false));
  EXPECT_TRUE(it.key(true, true)) << "a repeat is the option's too";
  EXPECT_EQ(it.rate(attention::none), fast_forward::default_factor);
  it.set_factor(6);
  EXPECT_EQ(it.rate(attention::none), 6U);
  EXPECT_TRUE(it.key(false, false));
  EXPECT_TRUE(it.running());
  EXPECT_EQ(it.rate(attention::none), 6U) << "nothing is held";

  EXPECT_TRUE(it.key(true, false));
  EXPECT_FALSE(it.running());
  EXPECT_EQ(it.rate(attention::none), 1U);
  EXPECT_TRUE(it.key(true, true));
  EXPECT_EQ(it.rate(attention::none), 1U) << "a repeat starts nothing";
  EXPECT_TRUE(it.key(false, false));
  EXPECT_EQ(it.rate(attention::none), 1U);
  EXPECT_EQ(it.starts(), 1U);
}

TEST(FastForward, AFactorIsKeptInsideTheBounds) {
  fast_forward it;
  it.set_factor(0);
  EXPECT_EQ(it.factor(), fast_forward::minimum_factor);
  it.set_factor(100);
  EXPECT_EQ(it.factor(), fast_forward::maximum_factor);
}

TEST(FastForward, LosingTheKeyboardLeavesThePaceAsItIs) {
  fast_forward it = switched_on();
  EXPECT_TRUE(it.key(true, false));
  it.release();
  EXPECT_EQ(it.rate(attention::none), fast_forward::default_factor);
  EXPECT_TRUE(it.key(true, true)) << "the finger never left the key";
  EXPECT_EQ(it.rate(attention::none), fast_forward::default_factor);
  EXPECT_TRUE(it.key(false, false));
  EXPECT_TRUE(it.key(true, false));
  it.release();
  EXPECT_EQ(it.rate(attention::none), 1U);
  EXPECT_TRUE(it.key(true, true));
  EXPECT_EQ(it.rate(attention::none), 1U);
}

TEST(FastForward, SwitchedOffItStopsAndTheBreakIsStillItsOwn) {
  fast_forward it = switched_on();
  EXPECT_TRUE(it.key(true, false));
  it.set_on(false);
  EXPECT_EQ(it.rate(attention::none), 1U);
  EXPECT_TRUE(it.key(true, true));
  EXPECT_TRUE(it.key(false, false)) << "the machine never had the make";
  EXPECT_FALSE(it.key(true, false));
  EXPECT_FALSE(it.key(false, false));
  it.set_on(true);
  EXPECT_EQ(it.rate(attention::none), 1U) << "on again, and not going";
}

TEST(FastForward, SwitchedOnUnderAHeldKeyTheMachineGetsItsBreak) {
  fast_forward it;
  EXPECT_FALSE(it.key(true, false));
  it.set_on(true);
  EXPECT_FALSE(it.key(true, true));
  EXPECT_EQ(it.rate(attention::none), 1U);
  EXPECT_FALSE(it.key(false, false));
}

TEST(FastForward, AFightThatStartsStopsIt) {
  fast_forward it = switched_on();
  EXPECT_TRUE(it.key(true, false));
  EXPECT_EQ(it.rate(attention::none), 4U);
  EXPECT_EQ(it.rate(attention::fight), 1U);
  EXPECT_EQ(it.rate(attention::fight), 1U);
  EXPECT_FALSE(it.running());
  EXPECT_TRUE(it.key(true, true));
  EXPECT_EQ(it.rate(attention::fight), 1U);
  EXPECT_TRUE(it.key(false, false));

  EXPECT_TRUE(it.key(true, false));
  EXPECT_TRUE(it.key(false, false));
  EXPECT_EQ(it.rate(attention::fight), 4U) << "pressed inside it";
  EXPECT_EQ(it.rate(attention::fight), 4U);
  EXPECT_EQ(it.rate(attention::none), 4U) << "and on past its end";
  EXPECT_EQ(it.rate(attention::fight), 1U) << "to the next one";
}

TEST(FastForward, AHeldUpLineKeepsItsTimeAndItGoesOnAfterIt) {
  fast_forward it = switched_on();
  EXPECT_TRUE(it.key(true, false));
  EXPECT_EQ(it.rate(attention::message), 1U);
  EXPECT_TRUE(it.running());
  EXPECT_EQ(it.rate(attention::none), 4U);
}

}  // namespace
}  // namespace amberfolio::host
