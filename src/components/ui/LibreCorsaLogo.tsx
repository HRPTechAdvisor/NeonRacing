import React from "react";
import type { LogoTone } from "./logo/geometry";
export type { LogoTone };
export interface LibreCorsaLogoProps {
 variant?: "full" | "compact" | "mark";
 size?: "sm" | "md" | "lg";
 className?: string;
 subtitle?: string;
 tone?: LogoTone;
}
export interface LibreCorsaMarkProps {
 className?: string;
 title?: string;
 tone?: LogoTone;
 detail?: "auto" | "full" | "small";
}
export const LibreCorsaMark: React.FC<LibreCorsaMarkProps> = ({className="h-10 w-10",title="NeonRacing",tone="on-dark"}) => (
 <svg viewBox="0 0 128 128" className={className} role={title ? "img" : undefined} aria-label={title || undefined} aria-hidden={!title} xmlns="http://www.w3.org/2000/svg">
 <rect width="128" height="128" rx="25" fill="var(--color-lc-void)" />
 <path d="M64 8 119 64 64 120 9 64Z" fill="none" stroke={tone==="mono"?"currentColor":"var(--color-lc-cyan)"} strokeWidth="3"/>
 <path d="M30 87 50 33H64L78 61 89 33H103L83 87H69L55 59 44 87Z" fill={tone==="mono"?"currentColor":"var(--color-nr-pink)"}/>
 <path d="M20 96h28l-7 9H13z" fill={tone==="mono"?"currentColor":"var(--color-lc-volt)"}/>
 <path d="M55 96h21l-7 9H48z" fill={tone==="mono"?"currentColor":"var(--color-nr-purple)"}/>
 <path d="M83 96h21l-7 9H76z" fill={tone==="mono"?"currentColor":"var(--color-lc-cyan)"}/>
 </svg>
);
export const LibreCorsaLogo: React.FC<LibreCorsaLogoProps> = ({variant="full",size="md",className="",subtitle,tone="on-dark"})=>{
 if(variant==="mark")return <LibreCorsaMark className={className||"h-10 w-10"} tone={tone}/>;
 const sizes={sm:"h-8 w-8",md:"h-11 w-11",lg:"h-14 w-14"};
 const words={sm:"text-lg",md:"text-2xl",lg:"text-[clamp(1.5rem,min(7vw,7vh),2.8rem)]"};
 return <div translate="no" dir="ltr" data-toast-avoid="" className={`inline-flex max-w-full items-center gap-2 select-none ${className}`}>
 <LibreCorsaMark className={`${sizes[size]} shrink-0`} tone={tone} title=""/>
 <div className="flex min-w-0 flex-col">
 <span className={`font-black italic leading-none tracking-tight ${words[size]} ${tone==="mono"?"text-current":tone==="on-light"?"text-lc-void":"text-lc-chalk"}`}>NEON<span className={tone==="mono"?"":"text-nr-pink"}>RACING</span></span>
 <span className="text-[9px] font-bold uppercase tracking-wide text-lc-cyan">HRPTechAdvisor · Sean J. Smith · DJTP</span>
 {variant==="full"&&<><span className="text-[9px] font-bold uppercase tracking-wide text-lc-volt">THE REAL ESTABLISHED PORTAL</span>{subtitle&&<span className="text-[10px] text-lc-slate">{subtitle}</span>}</>}
 </div></div>;
};
