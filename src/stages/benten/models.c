#include "archives/buffers.h"
#include "stages/models.h"

#define TEX(id) &stage3_textures.set_##id.list
#define MODEL(offset) ((Model *)(stage_buffer + (offset)))
#define UV_ANIMATION(offset)                                                   \
    ((UvAnimation *)(stage_buffer + STAGE3_OFFSET(offset)))

Model *stage3_group0_models[115] = {
#include "content/stage3_group0_models.inc"
};

TextureList *stage3_group0_textures[115] = {
    TEX(108), TEX(107), TEX(109), TEX(110), TEX(111), TEX(112), TEX(113),
    TEX(114), TEX(115), TEX(117), TEX(116), TEX(119), TEX(118), TEX(120),
    TEX(122), TEX(121), TEX(123), TEX(125), TEX(124), TEX(126), TEX(128),
    TEX(127), TEX(129), TEX(131), TEX(130), TEX(132), TEX(134), TEX(133),
    TEX(142), TEX(143), TEX(144), TEX(145), TEX(146), TEX(147), TEX(148),
    TEX(149), TEX(150), TEX(151), TEX(152), TEX(153), TEX(154), TEX(155),
    TEX(156), TEX(157), TEX(158), TEX(159), TEX(160), TEX(161), TEX(162),
    TEX(135), TEX(136), TEX(137), TEX(138), TEX(139), TEX(140), TEX(141),
    TEX(163), TEX(164), TEX(165), TEX(166), TEX(167), TEX(168), TEX(169),
    TEX(170), TEX(171), TEX(172), TEX(173), TEX(174), TEX(175), TEX(176),
    TEX(177), TEX(178), TEX(179), TEX(180), TEX(181), TEX(182), TEX(183),
    TEX(184), TEX(185), TEX(186), TEX(188), TEX(187), TEX(189), TEX(190),
    TEX(192), TEX(191), TEX(194), TEX(193), TEX(196), TEX(195), TEX(198),
    TEX(197), TEX(199), TEX(200), TEX(201), TEX(202), TEX(204), TEX(203),
    TEX(205), TEX(206), TEX(207), TEX(208), TEX(209), TEX(210), TEX(211),
    TEX(212), TEX(213), TEX(214), TEX(215), TEX(216), TEX(217), TEX(218),
    TEX(219), TEX(220), TEX(221),
};

Model *stage3_group0_lod_models[115] = {
#include "content/stage3_group0_lod_models.inc"
};

TextureList *stage3_group0_lod_textures[115] = {
    TEX(001), TEX(000), TEX(002), TEX(003), TEX(004), TEX(005), TEX(006),
    TEX(007), TEX(008), TEX(010), TEX(009), TEX(012), TEX(011), TEX(013),
    TEX(015), TEX(014), TEX(016), TEX(018), TEX(017), TEX(019), TEX(021),
    TEX(020), TEX(022), TEX(024), TEX(023), TEX(025), TEX(027), TEX(026),
    TEX(035), TEX(036), TEX(037), TEX(038), TEX(039), TEX(040), TEX(041),
    TEX(042), TEX(043), TEX(044), TEX(045), TEX(046), TEX(047), TEX(048),
    TEX(049), TEX(050), TEX(051), TEX(052), TEX(053), TEX(054), TEX(055),
    TEX(028), TEX(029), TEX(030), TEX(031), TEX(032), TEX(033), TEX(034),
    TEX(056), TEX(057), TEX(058), TEX(059), TEX(060), TEX(061), TEX(062),
    TEX(063), TEX(064), TEX(065), TEX(066), TEX(067), TEX(068), TEX(069),
    TEX(070), TEX(071), TEX(072), TEX(073), TEX(074), TEX(075), TEX(076),
    TEX(077), TEX(078), TEX(079), TEX(081), TEX(080), TEX(082), TEX(083),
    TEX(085), TEX(084), TEX(087), TEX(086), TEX(089), TEX(088), TEX(091),
    TEX(090), TEX(092), TEX(093), TEX(094), TEX(095), TEX(097), TEX(096),
    TEX(098), TEX(099), TEX(100), TEX(101), TEX(102), TEX(103), 0,
    0,        0,        0,        0,        0,        0,        0,
    TEX(104), TEX(105), TEX(106),
};

Model *stage3_group1_models[88] = {
#include "content/stage3_group1_models.inc"
};

TextureList *stage3_group1_textures[88] = {
    TEX(628), TEX(629), TEX(630), TEX(631), TEX(632), TEX(633), TEX(634),
    TEX(639), TEX(641), TEX(640), TEX(642), TEX(643), TEX(644), TEX(645),
    TEX(646), TEX(647), TEX(648), TEX(649), TEX(650), TEX(651), TEX(652),
    TEX(653), TEX(635), TEX(636), TEX(637), TEX(638), TEX(654), TEX(655),
    TEX(656), TEX(657), TEX(658), TEX(659), TEX(660), TEX(661), TEX(662),
    TEX(663), TEX(664), TEX(665), TEX(666), TEX(667), TEX(668), TEX(669),
    TEX(670), TEX(671), TEX(672), TEX(673), TEX(674), TEX(675), TEX(676),
    TEX(677), TEX(678), TEX(679), TEX(680), TEX(681), TEX(682), TEX(683),
    TEX(684), TEX(685), TEX(686), TEX(687), TEX(688), TEX(689), TEX(690),
    TEX(691), TEX(692), TEX(693), TEX(694), TEX(695), TEX(696), TEX(697),
    TEX(698), TEX(699), TEX(700), TEX(701), TEX(702), TEX(704), TEX(705),
    TEX(706), TEX(707), TEX(708), TEX(709), TEX(710), TEX(711), TEX(712),
    TEX(703), TEX(713), TEX(714), TEX(715),
};

Model *stage3_group2_models[239] = {
#include "content/stage3_group2_models.inc"
};

TextureList *stage3_group2_textures[239] = {
    TEX(283), TEX(284), TEX(285), TEX(286), TEX(287), TEX(288), TEX(289),
    TEX(290), TEX(291), TEX(292), TEX(293), TEX(294), TEX(295), TEX(296),
    TEX(297), TEX(298), TEX(299), TEX(300), TEX(301), TEX(302), TEX(303),
    TEX(304), TEX(305), TEX(306), TEX(307), TEX(308), TEX(309), TEX(310),
    TEX(311), TEX(312), TEX(313), TEX(314), TEX(315), TEX(318), TEX(316),
    TEX(317), TEX(319), TEX(320), TEX(322), TEX(321), TEX(323), TEX(324),
    TEX(325), TEX(326), TEX(327), TEX(328), TEX(329), TEX(330), TEX(331),
    TEX(332), TEX(333), TEX(334), TEX(335), TEX(336), TEX(337), TEX(338),
    TEX(339), TEX(340), TEX(341), TEX(342), TEX(343), TEX(344), TEX(345),
    TEX(346), TEX(347), TEX(348), TEX(349), TEX(350), TEX(351), TEX(352),
    TEX(353), TEX(354), TEX(355), TEX(356), TEX(357), TEX(358), TEX(359),
    TEX(360), TEX(361), TEX(362), TEX(363), TEX(364), TEX(365), TEX(366),
    TEX(367), TEX(368), TEX(369), TEX(370), TEX(371), TEX(375), TEX(376),
    TEX(377), TEX(378), TEX(379), TEX(380), TEX(381), TEX(382), TEX(383),
    TEX(384), TEX(385), TEX(386), TEX(387), TEX(388), TEX(389), TEX(390),
    TEX(391), TEX(392), TEX(393), TEX(394), TEX(395), TEX(396), TEX(397),
    TEX(398), TEX(399), TEX(400), TEX(401), TEX(402), TEX(403), TEX(404),
    TEX(405), TEX(406), TEX(407), TEX(409), TEX(408), TEX(410), TEX(411),
    TEX(412), TEX(413), TEX(414), TEX(415), TEX(416), TEX(372), TEX(373),
    TEX(374), TEX(417), TEX(418), TEX(419), TEX(420), TEX(421), TEX(422),
    TEX(423), TEX(424), TEX(425), TEX(426), TEX(427), TEX(428), TEX(429),
    TEX(430), TEX(431), TEX(432), TEX(433), TEX(435), TEX(436), TEX(437),
    TEX(438), TEX(439), TEX(440), TEX(441), TEX(442), TEX(443), TEX(444),
    TEX(445), TEX(446), TEX(447), TEX(448), TEX(449), TEX(450), TEX(451),
    TEX(452), TEX(453), TEX(454), TEX(455), TEX(456), TEX(457), TEX(458),
    TEX(459), TEX(460), TEX(461), TEX(462), TEX(463), TEX(464), TEX(465),
    TEX(466), TEX(467), TEX(468), TEX(469), TEX(470), TEX(471), TEX(472),
    TEX(473), TEX(474), TEX(475), TEX(476), TEX(477), TEX(478), TEX(479),
    TEX(480), TEX(481), TEX(482), TEX(483), TEX(484), TEX(434), TEX(485),
    TEX(486), TEX(487), TEX(488), TEX(489), TEX(490), TEX(491), TEX(492),
    TEX(493), TEX(494), TEX(495), TEX(496), TEX(497), TEX(498), TEX(499),
    TEX(500), TEX(501), TEX(502), TEX(503), TEX(504), TEX(505), TEX(506),
    TEX(507), TEX(508), TEX(509), TEX(510), TEX(511), TEX(512), TEX(513),
    TEX(514), TEX(515), TEX(516), TEX(517), TEX(518), TEX(519), TEX(520),
    TEX(521),
};

CollisionModel *stage3_group2_collision[239] = {
#include "content/stage3_group2_collision.inc"
};

Model *stage3_group3_models[70] = {
#include "content/stage3_group3_models.inc"
};

TextureList *stage3_group3_textures[70] = {
    TEX(554), TEX(555), TEX(556), TEX(557), TEX(558), TEX(559), TEX(560),
    TEX(561), TEX(562), TEX(563), TEX(564), TEX(565), TEX(566), TEX(567),
    TEX(568), TEX(573), TEX(569), TEX(570), TEX(571), TEX(572), 0,
    TEX(574), TEX(575), TEX(576), TEX(577), TEX(578), TEX(579), TEX(580),
    TEX(581), TEX(582), TEX(583), TEX(584), TEX(585), TEX(586), TEX(587),
    TEX(588), TEX(589), TEX(590), TEX(591), TEX(592), TEX(593), TEX(594),
    TEX(595), TEX(596), TEX(597), TEX(598), TEX(599), TEX(600), TEX(601),
    TEX(602), TEX(603), TEX(604), TEX(605), TEX(606), TEX(607), TEX(608),
    TEX(609), TEX(610), TEX(611), TEX(612), TEX(613), 0,        0,
    TEX(614), TEX(615), TEX(616), TEX(617), TEX(618), TEX(619), TEX(620),
};

CollisionModel *stage3_group3_collision[71] = {
#include "content/stage3_group3_collision.inc"
};

Model *stage3_group3_alt_models[71] = {
#include "content/stage3_group3_alt_models.inc"
};

Model *stage3_group4_models[32] = {
#include "content/stage3_group4_models.inc"
};

TextureList *stage3_group4_textures[32] = {
    TEX(522), TEX(524), TEX(523), TEX(525), TEX(526), TEX(527), TEX(528),
    TEX(529), TEX(530), TEX(531), TEX(532), TEX(533), TEX(534), TEX(535),
    TEX(536), TEX(537), TEX(538), TEX(539), TEX(540), TEX(541), TEX(542),
    TEX(543), TEX(544), TEX(545), TEX(546), TEX(547), TEX(548), TEX(549),
    TEX(550), TEX(551), TEX(552), TEX(553),
};

UvAnimation *stage3_group4_uv[32] = {
#include "content/stage3_group4_uv.inc"
};

Model *stage3_group5_models[7] = {
    MODEL(0x15a61c), MODEL(0x15ac2c), MODEL(0x15b1d4), MODEL(0x15b2d0),
    MODEL(0x15b458), MODEL(0x15b5e0), MODEL(0x15cd7c),
};

TextureList *stage3_group5_textures[7] = {
    TEX(621), TEX(622), TEX(623), TEX(624), TEX(625), TEX(626), TEX(627),
};

UvAnimation *stage3_group5_uv[7] = {
    UV_ANIMATION(0x2dadcc), UV_ANIMATION(0x2dae04), UV_ANIMATION(0x2dae3c),
    UV_ANIMATION(0x2daecc), UV_ANIMATION(0x2daef4), UV_ANIMATION(0x2db11c),
    UV_ANIMATION(0x2daea4),
};

CollisionModel *stage3_group5_collision[8] = {
#include "content/stage3_group5_collision.inc"
};
