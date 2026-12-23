#!/usr/bin/env php-cgi
<?php
header("Content-Type: text/html");

$body = file_get_contents("php://input");

$current_dir = getcwd();
?>

<!DOCTYPE html>
<html>
<head>
    <title>PHP CGI Test</title>
</head>
<body>
    <h2>PHP CGI Execution Successful!</h2>

    <h3>Current Working Directory:</h3>
    <pre><?php echo htmlspecialchars($current_dir); ?></pre>
    
    <h3>Received POST Data:</h3>
    <pre>
<?php
$raw_post_data = file_get_contents("php://input");
echo htmlspecialchars($raw_post_data);
?>
    </pre>

    <h3>Environment Variables</h3>
    <table border="1">
        <tr><th>Key</th><th>Value</th></tr>
        <?php
        foreach ($_SERVER as $key => $value) {
            $display_value = is_array($value)
                ? print_r($value, true)
                : (string)$value;

            echo "<tr><td>" . htmlspecialchars((string)$key) .
                 "</td><td>" . htmlspecialchars($display_value) .
                 "</td></tr>";
        }
        ?>
    </table>
    
    <!-- <h3>Body:</h3>
    <pre><?php echo htmlspecialchars($body); ?></pre> -->
</body>
</html>