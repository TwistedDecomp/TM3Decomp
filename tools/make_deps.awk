# Normalize the single dependency rule emitted by PsyQ cpp or GNU as.
# Empty prerequisite rules let Make recover when a header is renamed or removed.
BEGIN { printf "%s:", target }
{
    for (i = (NR == 1 ? 2 : 1); i <= NF; i++) {
        if ($i == "\\") continue
        printf " %s", $i
        if ($i != source) inputs[$i] = 1
    }
}
END {
    print ""
    for (path in inputs) print path ":"
}
