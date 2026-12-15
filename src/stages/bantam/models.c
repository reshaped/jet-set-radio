#include "archives/buffers.h"
#include "textures/stage5.h"
#include "stages/models.h"

#define TEX(id) &stage5_01_set_##id

Model *stage5_group0_models[57] = {
#include "content/stage5_group0_models.inc"
};

TextureList *stage5_group0_textures[57] = {
    TEX(056), TEX(059), TEX(057), TEX(058), TEX(063), TEX(060), TEX(061),
    TEX(062), TEX(065), TEX(064), TEX(067), TEX(066), TEX(069), TEX(068),
    TEX(073), TEX(070), TEX(071), TEX(072), TEX(077), TEX(074), TEX(075),
    TEX(076), TEX(079), TEX(078), TEX(083), TEX(080), TEX(081), TEX(082),
    TEX(085), TEX(084), TEX(086), TEX(088), TEX(087), TEX(090), TEX(089),
    TEX(092), TEX(091), TEX(093), TEX(095), TEX(094), TEX(096), TEX(097),
    TEX(098), TEX(099), TEX(100), TEX(101), TEX(102), TEX(103), TEX(104),
    TEX(105), TEX(106), TEX(107), TEX(108), TEX(109), TEX(110), TEX(111),
    0,
};

Model *stage5_group0_lod_models[57] = {
#include "content/stage5_group0_lod_models.inc"
};

TextureList *stage5_group0_lod_textures[57] = {
    TEX(000), TEX(003), TEX(001), TEX(002), TEX(007), TEX(004), TEX(005),
    TEX(006), TEX(009), TEX(008), TEX(011), TEX(010), TEX(013), TEX(012),
    TEX(017), TEX(014), TEX(015), TEX(016), TEX(021), TEX(018), TEX(019),
    TEX(020), TEX(023), TEX(022), TEX(027), TEX(024), TEX(025), TEX(026),
    TEX(029), TEX(028), TEX(030), TEX(032), TEX(031), TEX(034), TEX(033),
    TEX(036), TEX(035), TEX(037), TEX(039), TEX(038), TEX(040), TEX(041),
    TEX(042), TEX(043), TEX(044), TEX(045), TEX(046), TEX(047), TEX(048),
    TEX(049), TEX(050), TEX(051), TEX(052), TEX(053), TEX(054), TEX(055),
    0,
};

Model *stage5_group1_models[83] = {
#include "content/stage5_group1_models.inc"
};

TextureList *stage5_group1_textures[83] = {
    TEX(380), TEX(381), TEX(382), TEX(383), TEX(384), TEX(385), TEX(386),
    TEX(387), TEX(388), TEX(389), TEX(390), TEX(391), TEX(392), TEX(393),
    TEX(394), TEX(395), TEX(396), TEX(397), TEX(398), TEX(399), TEX(400),
    TEX(401), TEX(402), TEX(403), TEX(404), TEX(405), TEX(406), TEX(407),
    TEX(408), TEX(409), TEX(410), TEX(411), TEX(412), TEX(413), TEX(414),
    TEX(415), TEX(416), TEX(417), TEX(418), TEX(419), TEX(420), TEX(421),
    TEX(422), TEX(423), TEX(424), TEX(425), TEX(426), TEX(427), TEX(428),
    TEX(429), TEX(430), TEX(431), TEX(432), TEX(433), TEX(434), TEX(435),
    TEX(436), TEX(437), TEX(438), TEX(439), TEX(440), TEX(441), TEX(442),
    TEX(443), TEX(444), TEX(445), TEX(446), TEX(447), TEX(448), TEX(449),
    TEX(451), TEX(450), TEX(452), TEX(453), TEX(454), TEX(455), TEX(456),
    TEX(457), TEX(458), TEX(459), TEX(460), TEX(461), 0,
};

Model *stage5_group1_lod_models[83] = {
#include "content/stage5_group1_lod_models.inc"
};

TextureList *stage5_group1_lod_textures[83] = {
    TEX(298), TEX(299), TEX(300), TEX(301), TEX(302), TEX(303), TEX(304),
    TEX(305), TEX(306), TEX(307), TEX(308), TEX(309), TEX(310), TEX(311),
    TEX(312), TEX(313), TEX(314), TEX(315), TEX(316), TEX(317), TEX(318),
    TEX(319), TEX(320), TEX(321), TEX(322), TEX(323), TEX(324), TEX(325),
    TEX(326), TEX(327), TEX(328), TEX(329), TEX(330), TEX(331), TEX(332),
    TEX(333), TEX(334), TEX(335), TEX(336), TEX(337), TEX(338), TEX(339),
    TEX(340), TEX(341), TEX(342), TEX(343), TEX(344), TEX(345), TEX(346),
    TEX(347), TEX(348), TEX(349), TEX(350), TEX(351), TEX(352), TEX(353),
    TEX(354), TEX(355), TEX(356), TEX(357), TEX(358), TEX(359), TEX(360),
    TEX(361), TEX(362), TEX(363), TEX(364), TEX(365), TEX(366), TEX(367),
    TEX(369), TEX(368), TEX(370), TEX(371), TEX(372), TEX(373), TEX(374),
    TEX(375), TEX(376), TEX(377), TEX(378), TEX(379), 0,
};

Model *stage5_group2_models[36] = {
#include "content/stage5_group2_models.inc"
};

TextureList *stage5_group2_textures[36] = {
    TEX(227), TEX(228), TEX(229), TEX(230), TEX(231), TEX(235),
    TEX(232), TEX(233), TEX(234), TEX(241), TEX(236), TEX(237),
    TEX(238), TEX(239), TEX(240), TEX(243), TEX(242), TEX(244),
    TEX(245), TEX(246), TEX(247), TEX(248), TEX(249), TEX(250),
    TEX(251), TEX(252), TEX(253), TEX(254), TEX(255), TEX(256),
    TEX(257), TEX(258), TEX(259), TEX(260), TEX(261), 0,
};

CollisionModel *stage5_group2_collision[36] = {
#include "content/stage5_group2_collision.inc"
};

Model *stage5_group2_lod_models[36] = {
#include "content/stage5_group2_lod_models.inc"
};

TextureList *stage5_group2_lod_textures[36] = {
    TEX(192), TEX(193), TEX(194), TEX(195), TEX(196), TEX(200),
    TEX(197), TEX(198), TEX(199), TEX(206), TEX(201), TEX(202),
    TEX(203), TEX(204), TEX(205), TEX(208), TEX(207), TEX(209),
    TEX(210), TEX(211), TEX(212), TEX(213), TEX(214), TEX(215),
    TEX(216), TEX(217), TEX(218), TEX(219), TEX(220), TEX(221),
    TEX(222), TEX(223), TEX(224), TEX(225), TEX(226), 0,
};

Model *stage5_group3_models[20] = {
#include "content/stage5_group3_models.inc"
};

TextureList *stage5_group3_textures[20] = {
    TEX(280), TEX(281), TEX(282), TEX(283), TEX(284), TEX(285), TEX(286),
    TEX(287), TEX(288), TEX(289), TEX(290), TEX(291), TEX(292), TEX(293),
    TEX(294), TEX(295), 0,        TEX(296), TEX(297), 0,
};

Model *stage5_group3_lod_models[20] = {
#include "content/stage5_group3_lod_models.inc"
};

TextureList *stage5_group3_lod_textures[20] = {
    TEX(262), TEX(263), TEX(264), TEX(265), TEX(266), TEX(267), TEX(268),
    TEX(269), TEX(270), TEX(271), TEX(272), TEX(273), TEX(274), TEX(275),
    TEX(276), TEX(277), 0,        TEX(278), TEX(279), 0,
};

CollisionModel *stage5_group3_collision[20] = {
#include "content/stage5_group3_collision.inc"
};

Model *stage5_group4_models[27] = {
#include "content/stage5_group4_models.inc"
};
