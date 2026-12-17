#include "Coordinate.h"
#include <sstream>
#include <iomanip>

// Constructor
Coordinate::Coordinate(double lat, double lon, double ori, int com)
{
    latitude = lat;
    longitude = lon;
    Orientation = ori;
    commando = com;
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

int Coordinate::getCommando() const
{
    return commando;
}

// Convert coordinate to string
std::string Coordinate::toString() const
{
    std::stringstream ss;

    ss << std::fixed << std::setprecision(4)
       << latitude << "," << longitude<<"," << std::setprecision(0) << Orientation << "," << commando;

    return ss.str();
}

Coordinate Coordinate::fromString(const std::string& message)
{
    std::stringstream ss(message);
    std::string latStr, lonStr, oriStr, comStr;

    std::getline(ss, latStr, ',');
    std::getline(ss, lonStr, ',');
    std::getline(ss, oriStr, ',');
    std::getline(ss, comStr, ',');


    double lat = std::stod(latStr);
    double lon = std::stod(lonStr);
    double ori = std::stod(oriStr);
    int com = std::stoi(comStr);

    return Coordinate(lat, lon, ori, com);
}