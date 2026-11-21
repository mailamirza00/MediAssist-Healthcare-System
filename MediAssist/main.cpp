#include "Patient.h"

int main()
{
    Patient p1(101, "Ali", 20);

    p1.setDetails("Fever", "General Medicine", 2);

    p1.display();

    return 0;
}