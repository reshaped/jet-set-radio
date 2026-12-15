#include "archives/buffers.h"
#include "archives/requests.h"

/* the texture set of each member of FONT3DTEX. every member is read to
 * demo_buffer, so every set gives the same three image addresses there,
 * FONT3D_IMAGE_BYTES apart. each set has a list and names of its own */
enum { FONT3D_IMAGE_BYTES = 0xa0 };

#define LETTER(i)                                                              \
    {                                                                          \
        {{0}}, {letter_textures[i].names, FONT3D_IMAGES},                      \
            {demo_buffer, demo_buffer + FONT3D_IMAGE_BYTES,                    \
             demo_buffer + 2 * FONT3D_IMAGE_BYTES},                            \
        {                                                                      \
            {&letter_textures[i].list, letter_textures[i].images}, {0, 0}      \
        }                                                                      \
    }

FontTextureSet letter_textures[FONT3D_TEXTURE_COUNT] = {
    LETTER(0),   LETTER(1),   LETTER(2),   LETTER(3),   LETTER(4),
    LETTER(5),   LETTER(6),   LETTER(7),   LETTER(8),   LETTER(9),
    LETTER(10),  LETTER(11),  LETTER(12),  LETTER(13),  LETTER(14),
    LETTER(15),  LETTER(16),  LETTER(17),  LETTER(18),  LETTER(19),
    LETTER(20),  LETTER(21),  LETTER(22),  LETTER(23),  LETTER(24),
    LETTER(25),  LETTER(26),  LETTER(27),  LETTER(28),  LETTER(29),
    LETTER(30),  LETTER(31),  LETTER(32),  LETTER(33),  LETTER(34),
    LETTER(35),  LETTER(36),  LETTER(37),  LETTER(38),  LETTER(39),
    LETTER(40),  LETTER(41),  LETTER(42),  LETTER(43),  LETTER(44),
    LETTER(45),  LETTER(46),  LETTER(47),  LETTER(48),  LETTER(49),
    LETTER(50),  LETTER(51),  LETTER(52),  LETTER(53),  LETTER(54),
    LETTER(55),  LETTER(56),  LETTER(57),  LETTER(58),  LETTER(59),
    LETTER(60),  LETTER(61),  LETTER(62),  LETTER(63),  LETTER(64),
    LETTER(65),  LETTER(66),  LETTER(67),  LETTER(68),  LETTER(69),
    LETTER(70),  LETTER(71),  LETTER(72),  LETTER(73),  LETTER(74),
    LETTER(75),  LETTER(76),  LETTER(77),  LETTER(78),  LETTER(79),
    LETTER(80),  LETTER(81),  LETTER(82),  LETTER(83),  LETTER(84),
    LETTER(85),  LETTER(86),  LETTER(87),  LETTER(88),  LETTER(89),
    LETTER(90),  LETTER(91),  LETTER(92),  LETTER(93),  LETTER(94),
    LETTER(95),  LETTER(96),  LETTER(97),  LETTER(98),  LETTER(99),
    LETTER(100), LETTER(101), LETTER(102), LETTER(103), LETTER(104),
    LETTER(105), LETTER(106), LETTER(107), LETTER(108), LETTER(109),
    LETTER(110), LETTER(111), LETTER(112), LETTER(113), LETTER(114),
    LETTER(115), LETTER(116), LETTER(117), LETTER(118), LETTER(119),
    LETTER(120), LETTER(121), LETTER(122), LETTER(123), LETTER(124),
    LETTER(125), LETTER(126), LETTER(127),
};
