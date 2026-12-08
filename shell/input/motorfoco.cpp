#include "motorfoco.h"
#include "areafocavel.h"

#include <QQmlEngine>
#include <QQuickItem>
#include <limits>

namespace {
QRectF retanguloNaCena(const QQuickItem *item)
{
    return item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
}

bool descendeDe(const QQuickItem *item, const QQuickItem *ancestral)
{
    for (auto *p = item; p; p = p->parentItem())
        if (p == ancestral)
            return true;
    return false;
}

// Pontuação de um candidato na direção pedida; menor é melhor, <0 = fora.
// Para os lados, só vale quem está na mesma "faixa"; para cima/baixo,
// itens na mesma faixa (que se sobrepõem no eixo perpendicular) sempre
// ganham dos de fora dela. Dentro disso, distância no eixo principal +
// 2x o desalinhamento no eixo perpendicular.
double pontuar(const QRectF &de, const QRectF &para, Entrada::Acao dir)
{
    const QPointF cDe = de.center(), cPara = para.center();
    double principal = 0, perpendicular = 0;
    switch (dir) {
    case Entrada::Direita:
        if (cPara.x() <= cDe.x() + 0.5) return -1;
        principal = std::max(0.0, para.left() - de.right());
        perpendicular = std::max({0.0, para.top() - de.bottom(), de.top() - para.bottom()});
        break;
    case Entrada::Esquerda:
        if (cPara.x() >= cDe.x() - 0.5) return -1;
        principal = std::max(0.0, de.left() - para.right());
        perpendicular = std::max({0.0, para.top() - de.bottom(), de.top() - para.bottom()});
        break;
    case Entrada::Baixo:
        if (cPara.y() <= cDe.y() + 0.5) return -1;
        principal = std::max(0.0, para.top() - de.bottom());
        perpendicular = std::max({0.0, para.left() - de.right(), de.left() - para.right()});
        break;
    case Entrada::Cima:
        if (cPara.y() >= cDe.y() - 0.5) return -1;
        principal = std::max(0.0, de.top() - para.bottom());
        perpendicular = std::max({0.0, para.left() - de.right(), de.left() - para.right()});
        break;
    default:
        return -1;
    }
    // Desempate pelo centro, para preferir o item mais alinhado.
    const bool horizontal = dir == Entrada::Direita || dir == Entrada::Esquerda;
    const double desvioCentro = horizontal ? std::abs(cPara.y() - cDe.y()) : std::abs(cPara.x() - cDe.x());
    // Para os lados, só dentro da faixa (não pula para a linha de cima/baixo).
    if (horizontal && perpendicular > 0)
        return -1;
    const double foraDaFaixa = perpendicular > 0 ? 1e6 : 0;
    return foraDaFaixa + principal + 2.0 * perpendicular + 0.01 * desvioCentro;
}
} // namespace

MotorFoco::MotorFoco(QObject *parent)
    : QObject(parent)
{
    connect(Entrada::instancia(), &Entrada::acionada, this, &MotorFoco::aoAcionar);
}

MotorFoco *MotorFoco::instancia()
{
    static MotorFoco *unico = new MotorFoco(Entrada::instancia());
    return unico;
}

MotorFoco *MotorFoco::create(QQmlEngine *, QJSEngine *)
{
    auto *m = instancia();
    QJSEngine::setObjectOwnership(m, QJSEngine::CppOwnership);
    return m;
}

void MotorFoco::setEscopo(QQuickItem *escopo)
{
    if (escopo == m_escopo)
        return;
    m_escopo = escopo;
    emit escopoChanged();
    if (m_escopo && (!m_atual || !descendeDe(m_atual, m_escopo)))
        selecionarInicial();
}

void MotorFoco::selecionar(AreaFocavel *area)
{
    if (area == m_atual)
        return;
    if (m_atual)
        m_atual->definirSelecionado(false);
    m_atual = area;
    if (m_atual)
        m_atual->definirSelecionado(true);
    emit atualChanged();
}

QList<AreaFocavel *> MotorFoco::candidatas() const
{
    QList<AreaFocavel *> lista;
    for (auto *a : m_areas) {
        if (!a->alcancavel())
            continue;
        if (m_escopo && !descendeDe(a, m_escopo))
            continue;
        if (m_atual && a->window() != m_atual->window())
            continue;
        lista.append(a);
    }
    return lista;
}

bool MotorFoco::mover(Entrada::Acao direcao)
{
    if (!m_atual || !m_atual->alcancavel()) {
        selecionarInicial();
        return m_atual != nullptr;
    }
    if (m_atual->capturaLados() && (direcao == Entrada::Esquerda || direcao == Entrada::Direita)) {
        emit m_atual->lado(direcao == Entrada::Direita ? 1 : -1);
        return true;
    }
    if (AreaFocavel *fixo = m_atual->vizinhoFixo(direcao); fixo && fixo->alcancavel()) {
        selecionar(fixo);
        return true;
    }
    const QRectF de = retanguloNaCena(m_atual);
    AreaFocavel *melhor = nullptr;
    double melhorNota = std::numeric_limits<double>::max();
    for (auto *a : candidatas()) {
        if (a == m_atual)
            continue;
        const double nota = pontuar(de, retanguloNaCena(a), direcao);
        if (nota >= 0 && nota < melhorNota) {
            melhorNota = nota;
            melhor = a;
        }
    }
    if (!melhor) {
        emit bateuNaBorda(direcao);
        return false;
    }
    selecionar(melhor);
    return true;
}

void MotorFoco::confirmar()
{
    if (m_atual && m_atual->alcancavel())
        emit m_atual->confirmado();
}

void MotorFoco::selecionarInicial()
{
    AreaFocavel *escolhida = nullptr;
    QPointF melhor;
    for (auto *a : candidatas()) {
        if (a->inicial()) {
            escolhida = a;
            break;
        }
        const QPointF p = retanguloNaCena(a).topLeft();
        if (!escolhida || p.y() < melhor.y() || (p.y() == melhor.y() && p.x() < melhor.x())) {
            escolhida = a;
            melhor = p;
        }
    }
    selecionar(escolhida);
}

void MotorFoco::registrar(AreaFocavel *area)
{
    if (!m_areas.contains(area))
        m_areas.append(area);
    if (area->inicial() && !m_atual && area->alcancavel())
        selecionar(area);
}

void MotorFoco::remover(AreaFocavel *area)
{
    m_areas.removeAll(area);
    if (m_atual == area) {
        m_atual = nullptr;
        emit atualChanged();
    }
}

void MotorFoco::habilitadoMudou(AreaFocavel *area)
{
    if (area == m_atual && !area->habilitado())
        selecionarInicial();
}

void MotorFoco::aoAcionar(Entrada::Acao acao)
{
    switch (acao) {
    case Entrada::Cima:
    case Entrada::Baixo:
    case Entrada::Esquerda:
    case Entrada::Direita:
        mover(acao);
        break;
    case Entrada::Confirmar:
        confirmar();
        break;
    default:
        break;
    }
}
