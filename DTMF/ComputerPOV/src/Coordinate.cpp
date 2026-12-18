#include "Coordinate.h"
#include <sstream>
#include <iomanip>

// Constructor
Coordinate::Coordinate(double lat, double lon, double ori, double act)
{
    latitude = lat;
    longitude = lon;
    Orientation = ori;
    action = act;
}

// Getters
double Coordinate::getLatitude() const
{
    return latitude;
}

double Coordinate::getLongitude() const
{
    return longitude;
}

double Coordinate::getOrientation() const
{
    return Orientation;
}

double Coordinate::getAction() const
{
    return action;
}

// Convert coordinate to string
std::string Coordinate::toString() const
{
    std::stringstream ss;

    ss << std::fixed << std::setprecision(4)
       << latitude << "," << longitude<<"," << std::setprecision(0) << Orientation << "," << action;

    return ss.str();
}

Coordinate Coordinate::fromString(const std::string& message)
{
    std::stringstream ss(message);
    std::string latStr, lonStr, oriStr, actStr;

    std::getline(ss, latStr, ',');
    std::getline(ss, lonStr, ',');
    std::getline(ss, oriStr, ',');
    std::getline(ss, actStr, ',');

    double lat = std::stod(latStr);
    double lon = std::stod(lonStr);
    double ori = std::stod(oriStr);
    double act = std::stod(actStr);

    return Coordinate(lat, lon, ori, act);
}