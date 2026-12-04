
<?php
header('Content-Type: application/json; charset=utf-8');

$token = '';

if ($_SERVER['REQUEST_METHOD'] !== 'POST') {
    http_response_code(405);
    exit(json_encode(['error' => 'Csak POST engedelyezett']));
}

if (!hash_equals($token, isset($_SERVER['HTTP_X_API_KEY']) ? $_SERVER['HTTP_X_API_KEY'] : '')) {
    http_response_code(401);
    exit(json_encode(['error' => 'Hibas API kulcs']));
}

$adat = json_decode(file_get_contents('php://input'), true);

if (!is_array($adat)) {
    http_response_code(400);
    exit(json_encode(['error' => 'Hibas JSON']));
}

$mezok = ['lux', 'soil_adc'];

foreach ($mezok as $mezo) {
    if (!isset($adat[$mezo]) || !is_numeric($adat[$mezo])) {
        http_response_code(400);
        exit(json_encode(['error' => 'Hibas meresi adat']));
    }
}

$meres = [
    'timestamp' => date('c'),
    'lux' => (float)$adat['lux'],
    'soil_adc' => (int)$adat['soil_adc'],
    'temperature' => isset($adat['temperature']) && is_numeric($adat['temperature'])
    ? (float)$adat['temperature']
    : null
];

$fajl = __DIR__ . '/meres.json';

if (file_put_contents(
    $fajl,
    json_encode($meres, JSON_PRETTY_PRINT),
    LOCK_EX
) === false) {
    http_response_code(500);
    exit(json_encode(['error' => 'Mentési hiba']));
}
// Mérési előzmények tárolása
$elozmenyFajl = __DIR__ . '/elozmenyek.json';

$elozmenyek = [];

if (file_exists($elozmenyFajl)) {
    $tarolt = json_decode(
        file_get_contents($elozmenyFajl), true
    );

    if (is_array($tarolt)) {
        $elozmenyek = $tarolt;
    }
}

$elozmenyek[] = $meres;

// Csak az utolsó 24 óra méréseinek megtartása
$hatar = time() - 86400;

$elozmenyek = array_values(array_filter(
    $elozmenyek,
    function ($elem) use ($hatar) {
        return strtotime($elem['timestamp']) >= $hatar;
    }
));

if (file_put_contents(
    $elozmenyFajl,
    json_encode($elozmenyek, JSON_PRETTY_PRINT),
    LOCK_EX
) === false) {
    http_response_code(500);
    exit(json_encode(['error' => 'Elozmenymentesi hiba']));
}

echo json_encode(['status' => 'ok']);
