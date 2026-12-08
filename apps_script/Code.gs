/**
 * Controle de Acesso com Log na Nuvem — receptor no Google Apps Script.
 *
 * Grava cada tentativa enviada pelo ESP32 (HTTP POST JSON) numa aba da planilha.
 *
 * Instalação:
 *  1. Crie uma planilha Google -> Extensões -> Apps Script, cole este arquivo.
 *  2. Configurações do projeto -> Propriedades do script -> adicione
 *     LOG_TOKEN = o mesmo valor de LOG_TOKEN no secrets.h do ESP32.
 *  3. Implantar -> Nova implantação -> Tipo "App da Web"
 *     Executar como: Eu  |  Quem pode acessar: Qualquer pessoa
 *  4. Copie a URL (termina em /exec) para LOG_URL no secrets.h.
 *  Ao alterar o código, publique uma NOVA versão da implantação (a URL continua a mesma).
 *
 * Resposta: {"ok":true} quando gravou (ou se o evento já tinha sido gravado),
 *           {"ok":false,"erro":"..."} caso contrário. O ESP32 só tira o evento da
 *           fila quando recebe ok:true.
 * O Google responde ao POST com 302 para script.googleusercontent.com; o ESP32
 * segue esse redirect com GET (HTTPC_STRICT_FOLLOW_REDIRECTS) e lê o JSON abaixo.
 */

const ABA = 'Acessos';
const CABECALHO = ['Recebido em', 'Horário do evento', 'Dispositivo', 'Seq', 'Evento', 'Dígitos',
                   'Erros seguidos', 'Nível de bloqueio', 'Bloqueio (s)', 'Boot', 'Uptime (s)'];
const SEIS_HORAS_S = 21600;

function doPost(e) {
  try {
    if (!e || !e.postData || !e.postData.contents) return resposta({ ok: false, erro: 'sem corpo' });
    const dados = JSON.parse(e.postData.contents);

    const esperado = PropertiesService.getScriptProperties().getProperty('LOG_TOKEN');
    if (!esperado || dados.token !== esperado) return resposta({ ok: false, erro: 'token' });

    // Reenvio após timeout chega com o mesmo dispositivo+seq: grava só uma vez.
    const chave = 'seq:' + dados.dispositivo + ':' + dados.seq;
    const cache = CacheService.getScriptCache();
    if (cache.get(chave)) return resposta({ ok: true, duplicado: true });

    const lock = LockService.getScriptLock();
    lock.waitLock(10000);
    try {
      obterAba().appendRow([
        new Date(),
        dados.horario || '(sem NTP)',
        String(dados.dispositivo || ''),
        Number(dados.seq) || 0,
        String(dados.evento || ''),
        Number(dados.digitos) || 0,
        Number(dados.erros) || 0,
        Number(dados.nivel) || 0,
        Number(dados.bloqueio_s) || 0,
        Number(dados.boot) || 0,
        Number(dados.uptime_s) || 0,
      ]);
    } finally {
      lock.releaseLock();
    }
    cache.put(chave, '1', SEIS_HORAS_S);
    return resposta({ ok: true });
  } catch (err) {
    return resposta({ ok: false, erro: String(err) });
  }
}

// Teste rápido no navegador: abrir a URL /exec deve mostrar {"ok":true,"servico":"acesso"}.
function doGet() {
  return resposta({ ok: true, servico: 'acesso' });
}

function obterAba() {
  const planilha = SpreadsheetApp.getActiveSpreadsheet();
  let aba = planilha.getSheetByName(ABA);
  if (!aba) {
    aba = planilha.insertSheet(ABA);
    aba.appendRow(CABECALHO);
    aba.setFrozenRows(1);
    aba.getRange(1, 1, 1, CABECALHO.length).setFontWeight('bold');
  }
  return aba;
}

function resposta(obj) {
  return ContentService.createTextOutput(JSON.stringify(obj)).setMimeType(ContentService.MimeType.JSON);
}
