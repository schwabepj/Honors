//
//  Account.h
//  Honors
//

#ifndef Honors_Account_h
#define Honors_Account_h

class Account
{
    double PlayerChips; // chips can be fractional
    friend class Text;
public:
    int initialBet; //bet cannot be fractional
    void initialize(double c, int b)
    {
        PlayerChips = c;
    }
};


#endif
