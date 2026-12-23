#!/usr/bin/php-cgi
<?php
// Extract the custom SESSID your C++ server created from the HTTP_COOKIE env variable
$sessid = 'no_session';
if (isset($_SERVER['HTTP_COOKIE']) && preg_match('/SESSID=([^;]+)/', $_SERVER['HTTP_COOKIE'], $matches)) {
    $sessid = $matches[1];
}

// Track visits using a simple text file tied to the Session ID
$counterFile = sys_get_temp_dir() . "/visit_count_" . preg_replace('/[^a-zA-Z0-9]/', '', $sessid) . ".txt";

$count = 1;
if (file_exists($counterFile)) {
    $count = (int)file_get_contents($counterFile) + 1;
}
file_put_contents($counterFile, $count);

// Output HTTP Response
echo "Content-Type: text/html\r\n\r\n";
echo "<!DOCTYPE html><html><head><title>Counter</title></head>";
echo "<body style='background:#0b0f19; color:#f8fafc; font-family:monospace; text-align:center; padding:50px;'>";
echo "<h2>Session Tracker Active</h2>";
echo "<p>Your SESSID: <span style='color:#00babc;'>" . htmlspecialchars($sessid) . "</span></p>";
echo "<h3>You have visited this page <b style='color:#10b981; font-size:24px;'>" . $count . "</b> times.</h3>";
echo "</body></html>";
?>