/*
 Copyright 2020 Apotell

 Licensed under the Apache License, Version 2.0 (the "License");
 you may not use this file except in compliance with the License.
 You may obtain a copy of the License at

 http://www.apache.org/licenses/LICENSE-2.0

 Unless required by applicable law or agreed to in writing, software
 distributed under the License is distributed on an "AS IS" BASIS,
 WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 See the License for the specific language governing permissions and
 limitations under the License.
*/

// Diagnostics HLC reports for the source of this test, each checked against IEEE 1800-2023.
// Arguments: Compl1001.hlc
// Source: tests/Compl1001/comp1001.v
//
// CompAssignmentTruncation: the right-hand side has more significant bits than the target; the most
// significant bits are truncated (Sec 10.7).

#include <hlc/Events/EventType.h>
#include <hlc/Tests/Test.h>

#include <gtest/gtest.h>

namespace hlc {

class Compl1001Test : public Test {
 public:
  static void SetUpTestSuite() { Compile(__FILE__, {"-f", "Compl1001.hlc"}); }
  static void TearDownTestSuite() { Shutdown(); }
};

TEST_F(Compl1001Test, ReportsCompAssignmentTruncation) {
  // line 280: r3 = 32'h587f;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r3"), 280, 8), nullptr)
      << "r3 at line 280";
  // line 283: r6 = 32'h4e49;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r6"), 283, 8), nullptr)
      << "r6 at line 283";
  // line 284: r7 = 32'h6794;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r7"), 284, 8), nullptr)
      << "r7 at line 284";
  // line 289: r12 = 32'h3d89;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r12"), 289, 9), nullptr)
      << "r12 at line 289";
  // line 290: r13 = 32'h76ab;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r13"), 290, 9), nullptr)
      << "r13 at line 290";
  // line 293: r16 = 32'hc57;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r16"), 293, 9), nullptr)
      << "r16 at line 293";
  // line 295: r18 = 32'h29c0;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r18"), 295, 9), nullptr)
      << "r18 at line 295";
  // line 296: r19 = 32'h7ed1;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r19"), 296, 9), nullptr)
      << "r19 at line 296";
  // line 298: r21 = 32'h5f7a;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r21"), 298, 9), nullptr)
      << "r21 at line 298";
  // line 299: r22 = 32'h59cc;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r22"), 299, 9), nullptr)
      << "r22 at line 299";
  // line 302: r25 = 32'h35da;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r25"), 302, 9), nullptr)
      << "r25 at line 302";
  // line 304: r27 = 32'h418b;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r27"), 304, 9), nullptr)
      << "r27 at line 304";
  // line 305: r28 = 32'h6fb;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r28"), 305, 9), nullptr)
      << "r28 at line 305";
  // line 306: r29 = 32'h7839;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r29"), 306, 9), nullptr)
      << "r29 at line 306";
  // line 307: r30 = 32'h114b;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r30"), 307, 9), nullptr)
      << "r30 at line 307";
  // line 308: r31 = 32'h4ca3;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r31"), 308, 9), nullptr)
      << "r31 at line 308";
  // line 310: r33 = 32'h6e1d;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r33"), 310, 9), nullptr)
      << "r33 at line 310";
  // line 311: r34 = 32'h5d63;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r34"), 311, 9), nullptr)
      << "r34 at line 311";
  // line 313: r36 = 32'h5a38;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r36"), 313, 9), nullptr)
      << "r36 at line 313";
  // line 316: r39 = 32'h716b;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r39"), 316, 9), nullptr)
      << "r39 at line 316";
  // line 323: r46 = 32'hcbc;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r46"), 323, 9), nullptr)
      << "r46 at line 323";
  // line 325: r48 = 32'h3e4b;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r48"), 325, 9), nullptr)
      << "r48 at line 325";
  // line 328: r51 = 32'h76e9;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r51"), 328, 9), nullptr)
      << "r51 at line 328";
  // line 331: r54 = 32'h5359;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r54"), 331, 9), nullptr)
      << "r54 at line 331";
  // line 332: r55 = 32'h35be;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r55"), 332, 9), nullptr)
      << "r55 at line 332";
  // line 333: r56 = 32'h7c89;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r56"), 333, 9), nullptr)
      << "r56 at line 333";
  // line 336: r59 = 32'h1864;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r59"), 336, 9), nullptr)
      << "r59 at line 336";
  // line 340: r63 = 32'h5b1b;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r63"), 340, 9), nullptr)
      << "r63 at line 340";
  // line 343: r66 = 32'hd10;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r66"), 343, 9), nullptr)
      << "r66 at line 343";
  // line 346: r69 = 32'h59e1;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r69"), 346, 9), nullptr)
      << "r69 at line 346";
  // line 351: r74 = 32'h126b;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r74"), 351, 9), nullptr)
      << "r74 at line 351";
  // line 352: r75 = 32'h4707;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r75"), 352, 9), nullptr)
      << "r75 at line 352";
  // line 354: r77 = 32'h3b16;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r77"), 354, 9), nullptr)
      << "r77 at line 354";
  // line 356: r79 = 32'h7c6a;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r79"), 356, 9), nullptr)
      << "r79 at line 356";
  // line 357: r80 = 32'h2b87;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r80"), 357, 9), nullptr)
      << "r80 at line 357";
  // line 359: r82 = 32'hd80;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r82"), 359, 9), nullptr)
      << "r82 at line 359";
  // line 366: r89 = 32'h5098;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r89"), 366, 9), nullptr)
      << "r89 at line 366";
  // line 369: r92 = 32'h3e02;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r92"), 369, 9), nullptr)
      << "r92 at line 369";
  // line 370: r93 = 32'h38f8;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r93"), 370, 9), nullptr)
      << "r93 at line 370";
  // line 373: r96 = 32'h3adc;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r96"), 373, 9), nullptr)
      << "r96 at line 373";
  // line 374: r97 = 32'h5a68;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r97"), 374, 9), nullptr)
      << "r97 at line 374";
  // line 376: r99 = 32'hd4a;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r99"), 376, 9), nullptr)
      << "r99 at line 376";
  // line 378: r101 = 32'h33c8;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r101"), 378, 10), nullptr)
      << "r101 at line 378";
  // line 380: r103 = 32'h5ae8;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r103"), 380, 10), nullptr)
      << "r103 at line 380";
  // line 383: r106 = 32'h44f9;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r106"), 383, 10), nullptr)
      << "r106 at line 383";
  // line 389: r112 = 32'h3be4;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r112"), 389, 10), nullptr)
      << "r112 at line 389";
  // line 391: r114 = 32'h7331;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r114"), 391, 10), nullptr)
      << "r114 at line 391";
  // line 392: r115 = 32'hab0;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r115"), 392, 10), nullptr)
      << "r115 at line 392";
  // line 395: r118 = 32'h41d;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r118"), 395, 10), nullptr)
      << "r118 at line 395";
  // line 397: r120 = 32'h1ea0;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r120"), 397, 10), nullptr)
      << "r120 at line 397";
  // line 402: r125 = 32'h6ada;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r125"), 402, 10), nullptr)
      << "r125 at line 402";
  // line 405: r128 = 32'h7779;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r128"), 405, 10), nullptr)
      << "r128 at line 405";
  // line 412: r135 = 32'h58fe;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r135"), 412, 10), nullptr)
      << "r135 at line 412";
  // line 416: r139 = 32'h4e38;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r139"), 416, 10), nullptr)
      << "r139 at line 416";
  // line 417: r140 = 32'h1015;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r140"), 417, 10), nullptr)
      << "r140 at line 417";
  // line 420: r143 = 32'h6cf3;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r143"), 420, 10), nullptr)
      << "r143 at line 420";
  // line 421: r144 = 32'h2338;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r144"), 421, 10), nullptr)
      << "r144 at line 421";
  // line 425: r148 = 32'h18fc;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r148"), 425, 10), nullptr)
      << "r148 at line 425";
  // line 427: r150 = 32'h7986;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r150"), 427, 10), nullptr)
      << "r150 at line 427";
  // line 432: r155 = 32'h3b61;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r155"), 432, 10), nullptr)
      << "r155 at line 432";
  // line 436: r159 = 32'h2c4b;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r159"), 436, 10), nullptr)
      << "r159 at line 436";
  // line 440: r163 = 32'h3475;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r163"), 440, 10), nullptr)
      << "r163 at line 440";
  // line 442: r165 = 32'h71c5;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r165"), 442, 10), nullptr)
      << "r165 at line 442";
  // line 443: r166 = 32'h443e;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r166"), 443, 10), nullptr)
      << "r166 at line 443";
  // line 447: r170 = 32'h6d9f;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r170"), 447, 10), nullptr)
      << "r170 at line 447";
  // line 450: r173 = 32'h22d8;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r173"), 450, 10), nullptr)
      << "r173 at line 450";
  // line 451: r174 = 32'h3bad;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r174"), 451, 10), nullptr)
      << "r174 at line 451";
  // line 452: r175 = 32'h1b68;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r175"), 452, 10), nullptr)
      << "r175 at line 452";
  // line 453: r176 = 32'h615d;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r176"), 453, 10), nullptr)
      << "r176 at line 453";
  // line 454: r177 = 32'h473a;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r177"), 454, 10), nullptr)
      << "r177 at line 454";
  // line 456: r179 = 32'h1d5e;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r179"), 456, 10), nullptr)
      << "r179 at line 456";
  // line 458: r181 = 32'h378d;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r181"), 458, 10), nullptr)
      << "r181 at line 458";
  // line 460: r183 = 32'h3522;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r183"), 460, 10), nullptr)
      << "r183 at line 460";
  // line 461: r184 = 32'h6bef;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r184"), 461, 10), nullptr)
      << "r184 at line 461";
  // line 462: r185 = 32'h2d7c;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r185"), 462, 10), nullptr)
      << "r185 at line 462";
  // line 466: r189 = 32'h28f9;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r189"), 466, 10), nullptr)
      << "r189 at line 466";
  // line 468: r191 = 32'h40af;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r191"), 468, 10), nullptr)
      << "r191 at line 468";
  // line 469: r192 = 32'h2eb9;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r192"), 469, 10), nullptr)
      << "r192 at line 469";
  // line 470: r193 = 32'h6b1f;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r193"), 470, 10), nullptr)
      << "r193 at line 470";
  // line 473: r196 = 32'h381a;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r196"), 473, 10), nullptr)
      << "r196 at line 473";
  // line 479: r202 = 32'h58e6;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r202"), 479, 10), nullptr)
      << "r202 at line 479";
  // line 484: r207 = 32'ha48;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r207"), 484, 10), nullptr)
      << "r207 at line 484";
  // line 485: r208 = 32'h422a;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r208"), 485, 10), nullptr)
      << "r208 at line 485";
  // line 487: r210 = 32'h62ac;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r210"), 487, 10), nullptr)
      << "r210 at line 487";
  // line 488: r211 = 32'h3518;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r211"), 488, 10), nullptr)
      << "r211 at line 488";
  // line 489: r212 = 32'h7709;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r212"), 489, 10), nullptr)
      << "r212 at line 489";
  // line 490: r213 = 32'h786c;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r213"), 490, 10), nullptr)
      << "r213 at line 490";
  // line 491: r214 = 32'h63db;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r214"), 491, 10), nullptr)
      << "r214 at line 491";
  // line 496: r219 = 32'h6fec;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r219"), 496, 10), nullptr)
      << "r219 at line 496";
  // line 497: r220 = 32'h3cbe;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r220"), 497, 10), nullptr)
      << "r220 at line 497";
  // line 512: r235 = 32'h52fb;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r235"), 512, 10), nullptr)
      << "r235 at line 512";
  // line 513: r236 = 32'h3f25;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r236"), 513, 10), nullptr)
      << "r236 at line 513";
  // line 515: r238 = 32'h5fc9;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r238"), 515, 10), nullptr)
      << "r238 at line 515";
  // line 516: r239 = 32'h69ca;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r239"), 516, 10), nullptr)
      << "r239 at line 516";
  // line 519: r242 = 32'h189c;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r242"), 519, 10), nullptr)
      << "r242 at line 519";
  // line 520: r243 = 32'h3cb5;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r243"), 520, 10), nullptr)
      << "r243 at line 520";
  // line 521: r244 = 32'h2ee1;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r244"), 521, 10), nullptr)
      << "r244 at line 521";
  // line 524: r247 = 32'h370a;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r247"), 524, 10), nullptr)
      << "r247 at line 524";
  // line 526: r249 = 32'h743a;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r249"), 526, 10), nullptr)
      << "r249 at line 526";
  // line 527: r250 = 32'h1b77;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r250"), 527, 10), nullptr)
      << "r250 at line 527";
  // line 528: r251 = 32'hf1d;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r251"), 528, 10), nullptr)
      << "r251 at line 528";
  // line 531: r254 = 32'h415f;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r254"), 531, 10), nullptr)
      << "r254 at line 531";
  // line 538: #10; r144 = 4'h9;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r144"), 538, 15), nullptr)
      << "r144 at line 538";
  // line 541: #10; r74 = 22'h38ad;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r74"), 541, 14), nullptr)
      << "r74 at line 541";
  // line 547: #10; r214 = 30'h3839;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r214"), 547, 15), nullptr)
      << "r214 at line 547";
  // line 555: #10; r242 = 21'h527c;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r242"), 555, 15), nullptr)
      << "r242 at line 555";
  // line 583: #10; r31 = 32'h3c62;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r31"), 583, 14), nullptr)
      << "r31 at line 583";
  // line 606: #10; r74 = 31'he64;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r74"), 606, 14), nullptr)
      << "r74 at line 606";
  // line 623: #10; r239 = 19'h7f7c;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r239"), 623, 15), nullptr)
      << "r239 at line 623";
  // line 626: #10; r120 = 26'h5f9c;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r120"), 626, 15), nullptr)
      << "r120 at line 626";
  // line 651: #10; r125 = 15'h6f76;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r125"), 651, 15), nullptr)
      << "r125 at line 651";
  // line 656: #10; r163 = 32'h357d;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r163"), 656, 15), nullptr)
      << "r163 at line 656";
  // line 687: #10; r92 = 16'h5cb0;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r92"), 687, 14), nullptr)
      << "r92 at line 687";
  // line 700: #10; r39 = 12'h75f;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r39"), 700, 14), nullptr)
      << "r39 at line 700";
  // line 725: #10; r155 = 19'h69ae;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r155"), 725, 15), nullptr)
      << "r155 at line 725";
  // line 731: #10; r173 = 31'h818;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r173"), 731, 15), nullptr)
      << "r173 at line 731";
  // line 740: #10; r173 = 30'h254b;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r173"), 740, 15), nullptr)
      << "r173 at line 740";
  // line 749: #10; r179 = 13'h807;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r179"), 749, 15), nullptr)
      << "r179 at line 749";
  // line 777: #10; r21 = 12'h97c;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r21"), 777, 14), nullptr)
      << "r21 at line 777";
  // line 803: #10; r20 = 27'h7948;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r20"), 803, 14), nullptr)
      << "r20 at line 803";
  // line 821: #10; r80 = 19'h4198;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r80"), 821, 14), nullptr)
      << "r80 at line 821";
  // line 828: #10; r159 = 7'h5;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r159"), 828, 15), nullptr)
      << "r159 at line 828";
  // line 851: #10; r7 = 27'h61d3;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r7"), 851, 13), nullptr)
      << "r7 at line 851";
  // line 865: #10; r115 = 31'h222c;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r115"), 865, 15), nullptr)
      << "r115 at line 865";
  // line 866: #10; r21 = 10'hbc;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r21"), 866, 14), nullptr)
      << "r21 at line 866";
  // line 894: #10; r236 = 25'hdf4;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r236"), 894, 15), nullptr)
      << "r236 at line 894";
  // line 911: #10; r25 = 14'h2732;
  EXPECT_NE(findEvent(EventType::CompAssignmentTruncation, std::string_view("r25"), 911, 14), nullptr)
      << "r25 at line 911";
}

}  // namespace hlc

int main(int argc, char **argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
