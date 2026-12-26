# Rscript evaluar.R prefijo_salida /ruta/gold_piloto.csv
args <- commandArgs(trailingOnly=TRUE)
stopifnot(length(args)==2L)
leer <- function(p) read.csv(p,stringsAsFactors=FALSE,check.names=FALSE)
gold <- leer(args[2])
campos <- c("idioma","documento","sujeto","relacion","objeto","polaridad","modalidad")
stopifnot(all(campos %in% names(gold)))
clave <- function(x) {
  if(!nrow(x)) return(character())
  unique(do.call(paste,c(x[campos],sep="|")))
}
salida <- lapply(c("es","en"),function(idioma) {
  x <- leer(paste0(args[1],"_",idioma,".csv"))
  stopifnot(all(campos %in% names(x)))
  resueltas <- x[x$productor!="lss.observatorio.evidence" & nzchar(x$sujeto) &
                   nzchar(x$relacion) & nzchar(x$objeto),,drop=FALSE]
  pred <- clave(resueltas)
  ref <- clave(gold[gold$idioma==idioma,,drop=FALSE])
  tp <- length(intersect(pred,ref))
  fp <- length(setdiff(pred,ref))
  fn <- length(setdiff(ref,pred))
  dividir <- function(a,b) if(b) a/b else NA_real_
  data.frame(idioma=idioma,evidencias=nrow(x),firmas=length(pred),TP=tp,FP=fp,FN=fn,
    precision=dividir(tp,tp+fp),exhaustividad=dividir(tp,tp+fn),F1=dividir(2*tp,2*tp+fp+fn))
})
resumen <- do.call(rbind,salida)
print(resumen)
write.csv(resumen,paste0(args[1],"_evaluacion.csv"),row.names=FALSE,na="")
cat("Piloto de firmas recuperadas; revisar cobertura y errores antes de aceptar H26.\n")
