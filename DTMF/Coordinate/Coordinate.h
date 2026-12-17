#ifndef COORDINATE_H
#define COORDINATE_H
#include <string>

class Coordinate
{
private:
    double latitude;
    double longitude;
    double Orientation;
    int commando;

public:
    Coordinate(double lat, double lon, double ori, int com);

    double getLatitude() const;
    double getLongitude() const;
    double getOrientation() const;
    int getCommando() const;
    static Coordinate fromString(const std::string& message);
    std::string toString() const;
};

#endif