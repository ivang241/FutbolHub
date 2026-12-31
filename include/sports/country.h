
#ifndef FUTBOLHUB_COUNTRY_H
#define FUTBOLHUB_COUNTRY_H

typedef enum {
    REGION_NORTH_AMERICA,
    REGION_SOUTH_AMERICA,
    REGION_EUROPE,
    REGION_ASIA,
    REGION_AFRICA,
    REGION_OCEANIA
} CountryRegion;

typedef struct {
    char code[4];
    char name[80];
    char flag[16];

    CountryRegion region;

} Country;

const char *country_region_to_string(CountryRegion region);

#endif
