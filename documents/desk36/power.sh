#!/bin/sh
# The pipe closes on normal exit, crash or watchdog termination.
getprop() { timeout 2 lipc-get-prop com.lab126.powerd "$1" 2>/dev/null; }
setprop() { timeout 2 lipc-set-prop com.lab126.powerd "$1" "$2"; }
awake=$(getprop preventScreenSaver)
light=$(getprop flIntensity)
echo "power before: $awake light: $light"
restore() {
 if [ "$awake" = 0 ]; then setprop preventScreenSaver 0 || setprop preventScreenSaver 0; fi
 if [ "$dim" = yes ]; then setprop flIntensity "$light" || setprop flIntensity "$light"; fi
 echo "power after: $(getprop preventScreenSaver) light: $(getprop flIntensity)"
}
trap restore EXIT
trap 'exit 0' TERM INT
if [ "$awake" = 0 ]; then setprop preventScreenSaver 1; fi
case "$light" in
 [1-9]|1[0-9]|2[0-4]) dim=yes; setprop flIntensity 0;;
esac
read -r done
exit 0
