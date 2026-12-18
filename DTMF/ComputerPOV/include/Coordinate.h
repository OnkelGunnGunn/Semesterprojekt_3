#ifndef COORDINATE_H
#define COORDINATE_H
#include <string>

class Coordinate
{
private:
    double latitude;
    double longitude;
    double Orientation;
    double action;

public:
    Coordinate(double lat, double lon, double ori, double act);

    double getLatitude() const;
    double getLongitude() const;
    double getOrientation() const;
    double getAction() const;
    static Coordinate fromString(const std::string& message);
    std::string toString() const;
};

#endif