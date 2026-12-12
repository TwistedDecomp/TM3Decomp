#include "viewport_layout.h"

/* A count precedes each group of fixed-size layouts. The single-player group
 * stores two records. Its count exposes only the first to normal selection. */

struct {
    ViewportLayoutTable table;
    ViewportLayout records[2];
} singlePlayerLayouts = {
    { 1 },
    {
        { 300, 0, 0, 320, 240, {
            { 0, 0, { 0, 0, 0, 0 }, 0, 0 },
        } },
        { 240, 0, 0, 160, 240, {
            { 160, 0, { 0, 0, 0, 0 }, 0, 0 },
        } },
    }
};

struct {
    ViewportLayoutTable table;
    ViewportLayout records[5];
} twoPlayerLayouts = {
    { 5 },
    {
        { 240, 1, 0, 320, 120, {
            { 0, 0, { 0, 119, 320, 2 }, 0, 0 },
            { 0, 120, { 0, 0, 0, 0 }, 0, 0 },
        } },
        { 180, 1, 0, 160, 240, {
            { 0, 0, { 159, 0, 2, 240 }, 0, 0 },
            { 160, 0, { 0, 0, 0, 0 }, 0, 0 },
        } },
        { 125, 0, 1, 160, 120, {
            { 0, 0, { 0, 0, 0, 0 }, 160, 0 },
            { 160, 120, { 0, 0, 0, 0 }, 0, 120 },
        } },
        { 125, 1, 1, 160, 120, {
            { 0, 0, { 159, 0, 2, 120 }, 0, 120 },
            { 160, 0, { 0, 0, 0, 0 }, 160, 120 },
        } },
        { 125, 1, 1, 160, 120, {
            { 0, 0, { 0, 119, 160, 2 }, 160, 0 },
            { 0, 120, { 0, 0, 0, 0 }, 160, 120 },
        } },
    }
};

struct {
    ViewportLayoutTable table;
    ViewportLayout records[2];
} threePlayerLayouts = {
    { 2 },
    {
        { 125, 3, 0, 160, 120, {
            { 0, 0, { 159, 119, 161, 121 }, 0, 0 },
            { 160, 0, { 159, 0, 2, 120 }, 0, 0 },
            { 0, 120, { 0, 119, 160, 2 }, 0, 0 },
        } },
        { 96, 2, 0, 106, 240, {
            { 0, 0, { 105, 0, 2, 240 }, 0, 0 },
            { 106, 0, { 211, 0, 2, 240 }, 0, 0 },
            { 212, 0, { 0, 0, 0, 0 }, 0, 0 },
        } },
    }
};

struct {
    ViewportLayoutTable table;
    ViewportLayout records[1];
} fourPlayerLayouts = {
    { 1 },
    {
        { 125, 2, 0, 160, 120, {
            { 0, 0, { 159, 0, 2, 240 }, 0, 0 },
            { 160, 0, { 0, 119, 320, 2 }, 0, 0 },
            { 0, 120, { 0, 0, 0, 0 }, 0, 0 },
            { 160, 120, { 0, 0, 0, 0 }, 0, 0 },
        } },
    }
};

const ViewportLayoutTable *viewportLayoutTables[4] = {
    &singlePlayerLayouts.table, &twoPlayerLayouts.table, &threePlayerLayouts.table, &fourPlayerLayouts.table
};
