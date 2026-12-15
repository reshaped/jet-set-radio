/* arc cosine, as pi/2 less the arc sine, without setting errno */

extern float _in_asins(float x);
extern const float _HLFPAIS;

float _in_acoss(float x)
{
    return _HLFPAIS - _in_asins(x);
}
